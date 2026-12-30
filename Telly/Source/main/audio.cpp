#include "audio.hpp"
#include "broadcast.hpp"
#include "board.hpp"
#include "mixer.hpp"
#include "preferences.hpp"
#include "storage.hpp"
#include "voice.hpp"
#include "wake_pattern.hpp"
#include "radio_ear.hpp"
#include "test_input.hpp"
#include "esp_timer.h"
#include "freertos/idf_additions.h"
#include "esp_log.h"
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
// Publish the generation and action in the same word. A queued result
// can never escape across mute, station changes or a touch stop.
constexpr unsigned cmdBits=17,cmdMask=(1u<<cmdBits)-1;
static_assert(unsigned(port::timerCommand(86400))<=cmdMask);
std::atomic<unsigned> incoming{0},route{0};
std::atomic<int> airGain{256};
struct Input {unsigned generation; bool radio; int16_t samples[frames],reference[frames];};
using Ear=telly::air::Ear;
static_assert(frames==Ear::block);
Ear *ear=nullptr;
int16_t played[frames]{};
portMUX_TYPE outputLock=portMUX_INITIALIZER_UNLOCKED;
std::atomic<bool> mirror{false};
// A TX completion gives the exact speaker signal before DMA auto-clear.
// Capturing it here avoids assuming a fixed delay through the six buffers.
bool IRAM_ATTR sentBlock(i2s_chan_handle_t,i2s_event_data_t* event,void*){
    if(!mirror.load(std::memory_order_relaxed) || !event->dma_buf ||
       event->size!=frames*2*sizeof(int16_t))return false;
    const auto *samples=static_cast<const int16_t*>(event->dma_buf);
    portENTER_CRITICAL_ISR(&outputLock);
    for(int i=0;i<frames;i++)played[i]=samples[2*i];
    portEXIT_CRITICAL_ISR(&outputLock);
    return false;
}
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
    i2s_event_callbacks_t events{};
    events.on_sent=sentBlock;
    ESP_RETURN_ON_ERROR(i2s_channel_register_event_callback(tx,&events,nullptr),tag,"TX mirror");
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
    ++session;listening=false;incoming=0;
}
#include "wake_service.inc"
// A stop keyword requires an open command window. The separate
// single-breath matcher checks the wake phrase and action together.
int elapsed=0;
Command heard(Input &block,bool tap){
    using telly::air::Word;
    const bool on=block.radio;
    const bool awake=awaitingCommand();
    bool bypass=tap;
    if(on){
        // Practice and enrolment only use the existing wake-profile path.
        const auto word=wake&&!wake->running()?Word::None:
            ear->classify(block.samples,wake?wake->strength.load():1);
        if(word==Word::Complete || (awake && elapsed>=20 && word==Word::Stop)){
            clearRecognition();return Command::StopRadio;
        }
        if(!awake && word==Word::Name)bypass=true;
    }
    auto c=wake?wake->process(block,bypass):recognize(block.samples,frames,bypass);
    if(!on)return c;
    if(!awake||bypass)elapsed=0;
    if(awaitingCommand() && ++elapsed>=440)clearRecognition();
    // Leave unrelated actions to the normal command path with radio off.
    return port::duringRadio(c)?c:Command::Invalid;
}
void recognizeTask(void*){
    Input block{};unsigned previous=0;bool wasRadio=false;
    for(;;){
        if(wake)wake->sync();
        if(xQueueReceive(spoken,&block,pdMS_TO_TICKS(45))!=pdTRUE){
            if(previous && (!live||previous!=session)){
                clearRecognition();previous=0;
                if(wake)wake->clearStream();
                if(wasRadio && ear)ear->reset();
                wasRadio=false;
            }
            continue;
        }
        const auto id=block.generation;
        if(live && id==session && voiceReady() && (!block.radio||ear)){
            if(wake)wake->sync();
            if(id!=previous||wasRadio!=block.radio){
                clearRecognition();previous=id;
                if(wake)wake->clearStream();
                if(ear && (wasRadio||block.radio))ear->reset();
                wasRadio=block.radio;elapsed=0;
            }
            if(block.radio)ear->write(block.samples,block.reference);
            while(live && id==session && (!block.radio||ear->pop(block.samples))){
                auto c=heard(block,once.exchange(false));
                if(live && id==session && (!wake||wake->running())){
                    listening=awaitingCommand();
                    if(c!=Command::Invalid)incoming=(id<<cmdBits)|unsigned(c);
                }
                if(!block.radio)break;
            }
        }
        std::memset(&block,0,sizeof block);
    }
}
extern const uint8_t referenceClip[] asm("_binary_test_input_bin_start");
#include "radio_probe.inc"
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
        const bool duplex=mode==CommandMic&&live&&route.load()!=0;
        if(mirror.load()!=duplex){
            portENTER_CRITICAL(&outputLock);
            std::memset(played,0,sizeof played);
            portEXIT_CRITICAL(&outputLock);
            mirror=duplex;
        }
        const auto captureId=session.load();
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
                }else if(live && captureId==session && duplex==(route.load()!=0)){
                    input.generation=captureId;
                    input.radio=duplex;
                    if(duplex){
                        portENTER_CRITICAL(&outputLock);
                        std::memcpy(input.reference,played,sizeof played);
                        portEXIT_CRITICAL(&outputLock);
                    }
                    if(xQueueSend(spoken,&input,0)!=pdTRUE)invalidateVoice();
                }
            }
        }
        const bool rainy=rain&&!record;
        int16_t radio[frames];
        const bool stream=radioSlice(radio)&&!record&&!rainy;
        mix.mix(outBuf,volume,rainy,stream?radio:nullptr,listening,airGain);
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
// Called once before voiceReady() publishes the model pointers.
void initRadioVoice(){
    auto *memory=heap_caps_aligned_alloc(16,sizeof(Ear),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(memory){
        auto *unit=new(memory)Ear{};
        if(unit->open())ear=unit;
        else{unit->~Ear();heap_caps_free(memory);}
    }
    if(ear)probeRadio(*ear);
    ESP_LOGI(tag,"Radio echo ready=%d frame=%d",int(ear!=nullptr),ear?ear->size:0);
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
    jobs=xQueueCreate(6,sizeof(Job));spoken=xQueueCreateWithCaps(36,sizeof(Input),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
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
    const auto answer=incoming.exchange(0);
    const auto command=Command(answer&cmdMask);
    const auto desiredRoute=w.radio.wanted?w.radio.session:0;
    if(command!=Command::Invalid && (answer&~cmdMask)==(session.load()<<cmdBits) &&
       route==desiredRoute && (!desiredRoute||port::duringRadio(command)) &&
       r==Request::None && w.voice && live && !w.timerEditor && !w.blocked() && w.page!=Page::Teach){
        w.command(command);
        r=w.request;w.request=Request::None;
    }
    const auto nextRoute=w.radio.wanted?w.radio.session:0;
    if(nextRoute!=route.load()){
        live=false;once=false;requestOnce=false;invalidateVoice();route=nextRoute;
    }
    airGain=w.radio.fade(w.now);
    if(r==Request::VoiceOnce && w.voice){
        requestOnce=true;onceUntil=w.now+12000;
        r=Request::Stop;
    }
    if(w.now>=onceUntil||w.timerEditor)requestOnce=false;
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
    const bool radioReady=!w.radio.wanted||(voiceReady()&&ear);
    const bool listen=captureHere && radioReady && !w.timerEditor && w.voice && voiceReady() && !w.blocked() && !audioBusy && !fault &&
             w.page!=Page::Network && w.page!=Page::CityChoice && !speaker;
    if(live && !listen){live=false;invalidateVoice();}
    if(listen&&!live)live=true;
    if(listen&&requestOnce){once=true;requestOnce=false;}
    auto mic=fault||voiceFailed()?M::Failed:!w.voice?M::Off:!voiceReady()?M::Starting:!radioReady?M::Failed:
             listening?M::Listening:M::Waiting;
    if(mic!=h.mic){h.mic=mic;w.dirty=true;}
}
}
