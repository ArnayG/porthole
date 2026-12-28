#include "audio.hpp"
#include "effects.hpp"
#include "stream.hpp"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "usb_device_uac.h"
#include "tusb.h"
#include <atomic>
#include <new>

namespace board {
namespace {
using port::Route;
constexpr char tag[]="sound";
constexpr unsigned block=240;  // 5 ms at 48 kHz
constexpr unsigned wifiSize=32768;
using WifiQueue=Stream<wifiSize>;

i2s_chan_handle_t output=nullptr;
i2c_master_dev_handle_t codec=nullptr;
WifiQueue *network=nullptr;
Stream<4096> cable;
std::atomic<Route> route{Route::Local};
std::atomic<int> volume{5},hostVolume{100},peak{0};
std::atomic<bool> muted{false},playing{false},flush{false};
std::atomic<port::Cue> nextCue{port::Cue::None};
bool usbStarted=false,usbFailed=false;

esp_err_t setReg(uint8_t addr,uint8_t value){
    uint8_t b[]={addr,value};
    return i2c_master_transmit(codec,b,2,50);
}
esp_err_t updateReg(uint8_t addr,uint8_t keep,uint8_t bits){
    uint8_t current;
    ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(codec,&addr,1,&current,1,50),tag,"read DAC");
    return setReg(addr,(current&keep)|bits);
}

esp_err_t setupCodec(){
    ESP_RETURN_ON_ERROR(i2cDevice(es8311,&codec),tag,"ES8311");
    ESP_RETURN_ON_ERROR(setReg(0,0x1f),tag,"codec reset");
    wait(20);
    // ES8311 in slave mode. MCLK = 12.288 MHz, I2S Philips stereo, LRCK = 48 kHz.
    // Keep factory trim bits in the clock and mute registers.
    constexpr uint8_t config[][3]={
        {0x00,0,0x00},{0x00,0,0x80},{0x01,0,0x3f},{0x02,0x07,0},
        {0x03,0,0x10},{0x04,0,0x10},{0x05,0,0},{0x06,0xc0,3},
        {0x07,0xc0,0},{0x08,0,0xff},{0x09,0,0x0c},{0x0a,0,0x0c},
        {0x0d,0,0x01},{0x0e,0,2},{0x12,0,0},{0x13,0,0x10},
        {0x1c,0,0x6a},{0x37,0,8},{0x32,0,0xb3},{0x31,0x9f,0}
    };
    for(auto &r:config){
        esp_err_t status=r[1]?updateReg(r[0],r[1],r[2]):setReg(r[0],r[2]);
        ESP_RETURN_ON_ERROR(status,tag,"codec register %02x",r[0]);
    }
    return ESP_OK;
}

esp_err_t setupI2S(){
    i2s_chan_config_t tx=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    tx.dma_frame_num=block;tx.dma_desc_num=4;tx.auto_clear=true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&tx,&output,nullptr),tag,"I2S TX");
    i2s_std_config_t format{};
    format.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(48000);
    format.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
    format.gpio_cfg.mclk=mclk;format.gpio_cfg.bclk=bclk;format.gpio_cfg.ws=ws;
    format.gpio_cfg.dout=out;format.gpio_cfg.din=I2S_GPIO_UNUSED;
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(output,&format),tag,"I2S format");
    return i2s_channel_enable(output);
}

// Only this high-priority task owns I2S. The web and USB tasks publish raw
// signed little-endian samples on separate queues. Never block either bus on LCD.
void mix(void*){
    int16_t src[block+1],stereo[block*2];
    port::Effect effect;
    unsigned waitBlocks=0, meter=0, active=0;
    bool ready=false;
    Route old=Route::Local;
    int gain=0;
    for(;;){
        auto source=route.load();
        if(source!=old){
            ready=false;waitBlocks=active=0;old=source;
        }
        if(source!=Route::USB)cable.clear();
        if(network && (source!=Route::Wifi || flush.load())){
            network->clear();flush=false;
            if(source==Route::Wifi){ready=false;waitBlocks=active=0;}
        }
        unsigned n=0;
        if(source==Route::Wifi){
            // Prebuffer 170 ms for phone jitter. Short files start after 200 ms.
            unsigned have=network->available();
            if(have && (have>=8192 || ++waitBlocks>=40))ready=true;
            if(ready)n=network->pop(src,block);
        }else if(source==Route::USB) {
            // USB SOF and MCLK have independent clocks. Adjust one sample per
            // block near the queue limits to keep the latency bounded.
            unsigned have=cable.available();
            if(have && (have>=720 || ++waitBlocks>=5))ready=true;
            if(ready)n=cable.pop(src,have>1536?block+1:have<480?block-1:block);
        }
        if(n)active=20;
        else if(active)active--;
        playing=active!=0;
        int usbGain=source==Route::USB?(muted?0:hostVolume.load()):100;
        auto cue=nextCue.exchange(port::Cue::None);
        if(cue!=port::Cue::None)effect.trigger(cue);
        int target=volume.load()*256;
        unsigned high=0;
        for(unsigned i=0;i<block;i++){
            int sample=0;
            if(i<n)sample=src[i];
            else if(n==block-1 && i==n)sample=src[i-1];
            if(n==block+1 || n==block-1){
                // Interpolate the small rate correction evenly over the block.
                unsigned pos=i*(n-1);
                unsigned a=pos/(block-1),part=pos%(block-1);
                sample=src[a];
                if(part)sample+=(int(src[a+1])-sample)*int(part)/int(block-1);
            }
            sample=sample*usbGain/100;
            int magnitude=sample<0?-sample:sample;
            if(unsigned(magnitude)>high)high=magnitude;
            if(!effect.idle())sample=sample*3/4+effect.next()/2;
            gain+=port::clamp(target-gain,-12,12);
            int16_t mono=int16_t(port::clamp(sample*gain/2560,-32768,32767));
            stereo[2*i]=stereo[2*i+1]=mono;
        }
        meter=port::max(int(meter*94/100),port::min(100,int(high/145)));
        peak=int(meter);
        size_t sent=0;
        if(i2s_channel_write(output,stereo,sizeof stereo,&sent,60)!=ESP_OK||sent!=sizeof stereo)wait(2);
    }
}

esp_err_t usbData(uint8_t *bytes,size_t count,void*){
    if(route==Route::USB && count>0)cable.enqueue<2>(bytes,count);
    return ESP_OK;
}
esp_err_t startUSB(){
    if(usbFailed)return ESP_FAIL;
    if(usbStarted)return tud_connect()?ESP_OK:ESP_FAIL;
    uac_device_config_t config{};
    config.output_cb=usbData;
    config.set_mute_cb=[](uint32_t value,void*){muted=(value!=0);};
    config.set_volume_cb=[](uint32_t value,void*){hostVolume=port::clamp(int(value),0,100);};
    auto status=uac_device_init(&config);
    usbStarted=status==ESP_OK;usbFailed=!usbStarted;
    return status;
}
}
void silenceAmp(){
    // SC8002B shutdown is active HIGH. Keep it muted through clock startup.
    gpio_set_level(amp,1);gpio_set_direction(amp,GPIO_MODE_OUTPUT);
}
bool initSpeaker(){
    if(setupI2S()!=ESP_OK || setupCodec()!=ESP_OK)return false;
    void *mem=heap_caps_malloc(sizeof(WifiQueue),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(mem)network=new(mem)WifiQueue;
    if(xTaskCreatePinnedToCore(mix,"speaker",5120,nullptr,8,nullptr,0)!=pdPASS)return false;
    wait(40);
    gpio_set_level(amp,0);
    return true;
}

bool acceptingWifi(){return route==Route::Wifi;}
bool clearWifi(){
    if(!acceptingWifi())return false;
    flush=true;
    for(unsigned i=0;i<100 && flush;i++)wait(1);
    return !flush && acceptingWifi();
}
bool writeWifi(const uint8_t* data,size_t len,unsigned *buffered){
    if(!acceptingWifi() || !len || (len&1) || len>8192)return false;
    for(unsigned i=0;i<400 && acceptingWifi();i++){
        if(network->room()>=len/2 && network->enqueue<1>(data,len)){
            *buffered=wifiSize-network->room();
            return true;
        }
        wait(2);
    }
    return false;
}

void soundLoop(port::World &w){
    auto &hw=w.hw;
    auto sound=w.takeSound();
    if(!hw.codec)return;
    if(sound!=port::Cue::None)nextCue=sound;
    volume=w.volume;
    if(w.requested==Route::Local)hw.audioError=false;
    if(w.requested!=hw.live && !hw.audioError){
        route=Route::Local;
        if(hw.live==Route::Wifi){
            stopWifi();
            for(char &c:hw.key)c=0;
            for(auto &code:hw.codes)code={};
        }
        if(hw.live==Route::USB)tud_disconnect();
        hw.live=Route::Local;
        esp_err_t result=ESP_OK;
        if(w.requested==Route::Wifi)result=network?startWifi(hw):ESP_ERR_NO_MEM;
        if(w.requested==Route::USB)result=startUSB();
        if(result==ESP_OK){
            hw.live=w.requested;route=hw.live;
        }else{
            ESP_LOGE(tag,"Source failed: %s",esp_err_to_name(result));
            hw.audioError=true;
        }
    }
    hw.connected=hw.live==Route::USB?tud_mounted():hw.live==Route::Wifi&&wifiClient();
    hw.playing=hw.live!=Route::Local && playing.load();
    hw.level=hw.playing?peak.load():0;
}
}
