#include "audio.hpp"
#include "broadcast.hpp"
#include "board.hpp"
#include "mixer.hpp"
#include "preferences.hpp"
#include "storage.hpp"
#include "voice.hpp"
#include "wake_pattern.hpp"
#include "nvs.h"
#include <new>
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_partition.h"
#include "freertos/queue.h"
#include <atomic>
#include <cstring>

namespace board {
namespace {
using port::Note;
using port::Request;
using port::Page;
using port::Command;
using namespace willow;
constexpr char tag[]="sound";
extern const uint8_t clips[] asm("_binary_words_bin_start");
extern const uint8_t endClips[] asm("_binary_words_bin_end");
static_assert(sizeof(words::table)/sizeof(words::table[0])==words::count);

struct Partition {
    static const esp_partition_t *space;
    bool read(unsigned off,void *d,unsigned n){return esp_partition_read(space,off,d,n)==ESP_OK;}
    bool erase(unsigned off,unsigned n){return esp_partition_erase_range(space,off,n)==ESP_OK;}
    bool write(unsigned off,const void *d,unsigned n){return esp_partition_write(space,off,d,n)==ESP_OK;}
};
const esp_partition_t *Partition::space=nullptr;
Archive<Partition> archive{Partition{}};
int16_t *saved=nullptr,*draft=nullptr;
uint8_t *workspace=nullptr;

i2s_chan_handle_t tx=nullptr,rx=nullptr;
i2c_master_dev_handle_t codec=nullptr;
std::atomic<int> volume{5},peak{0},jaw{-1},length{0},duration{0};
std::atomic<bool> live{false},speaker{false},rain{false},rxOn{false},once{false},fault{false};
std::atomic<Note> note{Note::Idle};
std::atomic<bool> stopRecord{false},listening{false},audioBusy{false};
std::atomic<unsigned> session{1};
std::atomic<Command> incoming{Command::Invalid};
struct Input { unsigned generation; int16_t samples[frames]; };
struct Job {Request request;port::Phrase sentence;};
QueueHandle_t jobs=nullptr,spoken=nullptr;
bool hasArchive=false;
std::atomic<bool> opening{false};
bool requestOnce=false;
int64_t onceUntil=0;

esp_err_t setReg(uint8_t reg,uint8_t value){
    const uint8_t data[]={reg,value};
    return i2c_master_transmit(codec,data,2,45);
}
esp_err_t updateReg(uint8_t reg,uint8_t keep,uint8_t bits){
    uint8_t current=0;
    ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(codec,&reg,1,&current,1,45),tag,"ES8311 read");
    return setReg(reg,(current&keep)|bits);
}
esp_err_t setupCodec(){
    ESP_RETURN_ON_ERROR(i2cDevice(es8311,&codec),tag,"ES8311");
    ESP_RETURN_ON_ERROR(setReg(0,0x1f),tag,"codec reset");
    wait(20);
    // Slave, 4.096 MHz MCLK, Philips 16-bit. Start with the ADC bias,
    // analog front end and input selector powered off. Only DAC clocks run.
    constexpr uint8_t config[][3]={
        {0x00,0,0},{0x00,0,0x80},{0x01,0,0x3f},{0x02,0x07,0},
        {0x03,0,0x10},{0x04,0,0x10},{0x05,0,0},{0x06,0xc0,3},
        {0x07,0xc0,0},{0x08,0,0xff},{0x09,0,0x0c},{0x0a,0,0x0c},
        {0x0d,0,0x31},{0x0e,0,0x6a},{0x14,0,0},{0x17,0,0},
        {0x12,0,0},{0x13,0,0x10},{0x1c,0,0x6a},{0x37,0,8},
        {0x32,0,0xb7},{0x31,0x9f,0}
    };
    for(auto &r:config){
        auto status=r[1]?updateReg(r[0],r[1],r[2]):setReg(r[0],r[2]);
        ESP_RETURN_ON_ERROR(status,tag,"ES8311 register %02x",r[0]);
    }
    return ESP_OK;
}
esp_err_t setupI2S(){
    i2s_chan_config_t ch=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    ch.dma_frame_num=frames;ch.dma_desc_num=6;ch.auto_clear=true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&ch,&tx,&rx),tag,"I2S pair");
    i2s_std_config_t fmt{};
    fmt.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(rate);
    fmt.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
    fmt.gpio_cfg.mclk=mclk;fmt.gpio_cfg.bclk=bclk;fmt.gpio_cfg.ws=ws;
    fmt.gpio_cfg.dout=out;fmt.gpio_cfg.din=micData;
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(tx,&fmt),tag,"speaker init");
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(rx,&fmt),tag,"input init");
    return i2s_channel_enable(tx);
}
void disableInput(){
    if(rxOn.exchange(false)){
        if(i2s_channel_disable(rx)!=ESP_OK)fault=true;
    }
    // A hardware error on one register must not skip the other mute steps.
    const auto a=setReg(0x17,0),b=setReg(0x14,0),c=setReg(0x0e,0x6a),d=setReg(0x0d,0x31);
    if((a|b|c|d)!=ESP_OK)fault=true;
    peak=0;
}
bool enableInput(){
    if(setReg(0x0d,1)==ESP_OK && setReg(0x0e,2)==ESP_OK &&
       setReg(0x14,0x1a)==ESP_OK && setReg(0x16,0)==ESP_OK &&
       setReg(0x17,0xc8)==ESP_OK && i2s_channel_enable(rx)==ESP_OK){
        rxOn=true;return true;
    }
    fault=true;disableInput();return false;
}

// Recognition can occasionally take longer than one slice. Its input
// queue is bounded, never goes to disk, and is tagged across mute cycles.
void invalidateVoice(){
    ++session;listening=false;incoming=Command::Invalid;
}
#include "wake_service.inc"
void recognizeTask(void*){
    Input block{};unsigned previous=0;
    for(;;){
        if(wake)wake->sync();
        if(xQueueReceive(spoken,&block,pdMS_TO_TICKS(45))!=pdTRUE){
            if(previous && (!live||previous!=session)){
                clearRecognition();previous=0;
                if(wake)wake->clearStream();
            }
            continue;
        }
        const auto id=block.generation;
        if(live && id==session && voiceReady()){
            if(wake)wake->sync();
            if(id!=previous){
                clearRecognition();previous=id;
                if(wake)wake->clearStream();
            }
            const bool tap=once.exchange(false);
            auto c=wake?wake->process(block,tap):recognize(block.samples,frames,tap);
            if(live && id==session && (!wake||wake->running())){
                listening=awaitingCommand();
                if(c!=Command::Invalid)incoming=c;
            }
        }
        std::memset(&block,0,sizeof block);
    }
}
void handleJob(const Job &j,Mixer &mix){
    switch(j.request){
    case Request::Play:case Request::Unpack:
        if(duration>0)mix.replace({{},saved,duration.load()});
        break;
    case Request::Demo:
        if(note==Note::Review)mix.replace({{},draft,length.load()});
        break;
    case Request::Stop:mix.replace({});break;
    case Request::Record:
        mix.replace({});length=0;peak=0;note=Note::Opening;opening=false;
        break;
    case Request::Keep:{
        mix.replace({});
        if(rxOn)disableInput();
        muteAmp();
        const auto n=length.load();
        if(archive.save(draft,unsigned(n),workspace)){
            std::memcpy(saved,draft,size_t(n)*2);
            duration=n;
            std::memset(draft,0,limit*2);length=0;note=Note::Idle;
        }else note=Note::Review;
        break;
    }
    case Request::Discard:
        mix.replace({});
        if(draft)std::memset(draft,0,limit*2);
        length=0;note=Note::Idle;
        break;
    case Request::Delete:
        mix.replace({});
        if(rxOn)disableInput();
        muteAmp();
        if(archive.erase()){
            std::memset(saved,0,limit*2);std::memset(draft,0,limit*2);
            duration=0;length=0;note=Note::Idle;
        }else{
            if(archive.load(saved))duration=archive.count();
            else duration=0;
            note=Note::Error;
        }
        break;
    default:break;
    }
    if(j.sentence.used)mix.replace({j.sentence,nullptr,0,j.sentence.rings()});
}

void runSound(void*){
    int16_t in[frames*2]{},outBuf[frames*2]{};
    InputFilter filter;
    Input input{};
    Mixer mix(clips);
    int warmup=0,tail=0,errors=0;
    enum Mode{Quiet,CommandMic,RecordMic};
    Mode mode=Quiet;
    for(;;){
        Job j;
        while(xQueueReceive(jobs,&j,0)==pdTRUE){
            handleJob(j,mix);
            if(j.request==Request::Keep||j.request==Request::Delete)audioBusy=false;
        }
        const auto state=note.load();
        const bool record=state==Note::Opening || state==Note::Recording;
        if(mix.playing())tail=14;
        else if(tail>0)--tail;
        const Mode wanted=fault?Quiet:record?RecordMic:live&&!tail?CommandMic:Quiet;
        if(mode!=wanted){
            if(mode!=Quiet)disableInput();
            invalidateVoice();
            std::memset(in,0,sizeof in);std::memset(input.samples,0,sizeof input.samples);
            filter=InputFilter{};mode=Quiet;warmup=14;errors=0;
            if(wanted!=Quiet&&!fault&&enableInput())mode=wanted;
        }
        if(record&&(fault||stopRecord.exchange(false)||length>=int(limit))){
            if(mode!=Quiet){disableInput();mode=Quiet;}
            if(!fault&&length>=int(sampleRate/2))note=Note::Review;
            else{
                std::memset(draft,0,2*limit);
                note=Note::Error;length=0;
            }
        }
        if(mode!=Quiet){
            size_t received=0;
            // TX DMA drives the shared clock. RX is read only while explicitly
            // enabled. The first slices after power-up are discarded.
            if(i2s_channel_read(rx,in,sizeof in,&received,30)!=ESP_OK || received!=sizeof in){
                if(++errors>=5)fault=true;
            }else if(warmup>0)--warmup;
            else{
                errors=0;
                int maxSignal=filter.convert(in,input.samples);
                if(mode==RecordMic){
                    int n=length.load();
                    if(n+frames<=int(limit)){
                        std::memcpy(draft+n,input.samples,sizeof input.samples);
                        length=n+frames;peak=port::max(peak*9/10,maxSignal);
                        note=Note::Recording;
                    }
                }else if(live){
                    input.generation=session.load();
                    if(xQueueSend(spoken,&input,0)!=pdTRUE)invalidateVoice();
                }
            }
        }
        const bool rainy=rain&&!record;
        int16_t radio[frames];
        const bool stream=radioSlice(radio)&&mode==Quiet&&!record&&!rainy;
        mix.mix(outBuf,volume,rainy,stream?radio:nullptr,listening);
        jaw=mix.mouth();
        const bool audible=(!record && volume>0 && (tail>0||mix.raining()||stream));
        gpio_set_level(amp,audible?0:1);
        speaker=mix.playing()||tail>0;
        size_t sent=0;
        if(i2s_channel_write(tx,outBuf,sizeof outBuf,&sent,35)!=ESP_OK || sent!=sizeof outBuf)wait(2);
    }
}
bool loadArchive(){
    Partition::space=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,esp_partition_subtype_t(0x40),"notes");
    if(!Partition::space || Partition::space->size!=2*slotSize)return false;
    saved=static_cast<int16_t*>(heap_caps_calloc(limit,2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    draft=static_cast<int16_t*>(heap_caps_calloc(limit,2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    workspace=static_cast<uint8_t*>(heap_caps_malloc(4096,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    if(!saved||!draft||!workspace || !archive.load(saved))return false;
    duration=int(archive.count());
    return true;
}
}
void muteAmp(){
    gpio_set_level(amp,1);gpio_set_direction(amp,GPIO_MODE_OUTPUT);
}
bool captureRunning(){return rxOn.load();}
bool initSound(port::World &w){
    if(size_t(endClips-clips)!=words::bytes || setupI2S()!=ESP_OK || setupCodec()!=ESP_OK)return false;
    hasArchive=loadArchive();
    void* scratch=heap_caps_malloc(sizeof(WakeWorker),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(scratch){wake=new(scratch) WakeWorker{};wake->open();}
    w.hw.learnAvailable=wake&&wake->prefs;
    w.hw.store=hasArchive;w.hw.hasNote=duration>0;
    if(w.wrapped&&w.hw.hasNote)w.change(Page::Unwrap);
    else w.wrapped=false;
    volume=w.volume;
    jobs=xQueueCreate(6,sizeof(Job));spoken=xQueueCreate(36,sizeof(Input));
    if(!jobs||!spoken)return false;
    if(xTaskCreatePinnedToCore(runSound,"willow-audio",8192,nullptr,9,nullptr,0)!=pdPASS)return false;
    if(xTaskCreatePinnedToCore(recognizeTask,"willow-words",16384,nullptr,5,nullptr,1)!=pdPASS){
        fault=true;
    }
    return true;
}
void muteMicrophone(port::World &w){
    live=false;once=false;requestOnce=false;
    invalidateVoice();
    w.voice=false;w.hw.mic=port::Mic::Off;
    if(opening||note==Note::Recording||note==Note::Opening)stopRecord=true;
    w.dirty=true;
}
void soundLoop(port::World &w){
    using M=port::Mic;
    auto &h=w.hw;
    auto r=w.request;
    w.request=Request::None;
    if(!h.codec){w.phrase.used=0;return;}
    if(wake)wake->control(w);
    if(!w.voice||fault){
        if(live||requestOnce||once)muteMicrophone(w);
        if(fault)w.voice=false;
    }
    if(w.voice && voiceFailed()){
        muteMicrophone(w);
        w.message("Voice unavailable. Use touch.");
    }
    if(w.dropAnswer){
        w.dropAnswer=false;requestOnce=false;once=false;
        invalidateVoice();
    }
    const auto command=incoming.exchange(Command::Invalid);
    if(command!=Command::Invalid && r==Request::None && w.voice && live && !w.radio.wanted && !w.timerEditor && !w.blocked() && w.page!=Page::Teach){
        w.command(command);
        r=w.request;w.request=Request::None;
    }
    if(r==Request::VoiceOnce && w.voice){
        requestOnce=true;onceUntil=w.now+12000;
        r=Request::Stop;
    }
    if(w.now>=onceUntil||w.timerEditor||w.radio.wanted)requestOnce=false;
    if(r==Request::Pack || r==Request::Unpack){
        const bool wrap=r==Request::Pack;
        if(!setWrapped(wrap)){
            if(wrap){w.wrapped=false;w.change(Page::Gift);}
            w.message("Could not save gift setting");
        }
        if(wrap){muteMicrophone(w);r=Request::Stop;}
    }
    if((r==Request::Keep||r==Request::Delete||r==Request::Record) && (!hasArchive||audioBusy)){
        if(r==Request::Record)w.change(Page::Gift);
        w.message("Please try again");r=Request::None;
    }
    if(r==Request::Record && fault){
        w.change(Page::Gift);w.message("Microphone unavailable");r=Request::None;
    }
    const bool writing=r==Request::Keep||r==Request::Delete;
    if(r==Request::Delete)setWrapped(false);
    if(r==Request::Record){stopRecord=false;opening=true;}
    if(r==Request::Finish){stopRecord=true;r=Request::None;}
    if(r==Request::Keep)note=Note::Saving;
    if(r==Request::Delete)note=Note::Erasing;
    if(r==Request::Discard)note=Note::Idle;
    if((r!=Request::None||w.phrase.used) && !(audioBusy&&r==Request::None)){
        Job job{r,w.phrase};
        if(writing)audioBusy=true;
        if(xQueueSend(jobs,&job,3)!=pdTRUE){
            if(writing||r==Request::Record){note=Note::Error;opening=false;audioBusy=false;}
            w.message("Speaker busy. Try again.");
        }
    }
    w.phrase.used=0;
    const auto current=opening?Note::Opening:note.load();
    if(current==Note::Error)note=Note::Idle;
    if(h.note!=current){
        if(h.note==Note::Saving && current==Note::Review)w.message("Not saved. Try Save again.");
        if(h.note==Note::Erasing)w.message(current==Note::Idle?"Message erased":"Could not erase. Retry.");
        h.note=current;w.dirty=true;
    }
    if(h.hasNote!=(duration>0)){h.hasNote=duration>0;w.dirty=true;}
    if(h.playing!=speaker){h.playing=speaker;w.dirty=true;}
    h.recorded=length;h.peak=peak;h.speech=jaw;
    volume=w.volume;
    rain=w.rainEnd>w.now && w.bedside();
    // No command recognition on setup, typed text, confirmation screens,
    // or during private note review, playback or storage.
    const bool captureHere=w.page!=Page::Teach || (wake && port::recording(w.lesson) && w.now-w.lessonSince>=64);
    const bool listen=captureHere && !w.radio.wanted && !w.timerEditor && w.voice && voiceReady() && !w.blocked() && !audioBusy && !fault &&
             w.page!=Page::Network && w.page!=Page::CityChoice && !speaker;
    if(live && !listen){live=false;invalidateVoice();}
    if(listen&&!live)live=true;
    if(listen&&requestOnce){once=true;requestOnce=false;}
    auto mic=fault||voiceFailed()?M::Failed:(!w.voice||w.radio.wanted)?M::Off:!voiceReady()?M::Starting:
             listening?M::Listening:M::Waiting;
    if(mic!=h.mic){h.mic=mic;w.dirty=true;}
}
}
