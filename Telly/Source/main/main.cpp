#include "board.hpp"
#include "atlas.hpp"
#include "audio.hpp"
#include "broadcast.hpp"
#include "voice.hpp"
#include "preferences.hpp"
#include "net.hpp"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_rom_crc.h"
#include <cinttypes>
#include "miniz.h"

namespace {
extern const uint8_t compressed[] asm("_binary_art_z_start");
extern const uint8_t endArt[] asm("_binary_art_z_end");
uint8_t *unpackArt(){
    auto *art=static_cast<uint8_t*>(heap_caps_malloc(atlas::bytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!art)return nullptr;
    auto *decoder=static_cast<tinfl_decompressor*>(heap_caps_calloc(1,sizeof(tinfl_decompressor),MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if(!decoder){heap_caps_free(art);return nullptr;}
    size_t in=endArt-compressed,out=atlas::bytes;
    tinfl_init(decoder);
    const auto result=tinfl_decompress(decoder,compressed,&in,art,art,&out,
        TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
    heap_caps_free(decoder);
    if(result!=TINFL_STATUS_DONE||out!=atlas::bytes||in!=size_t(endArt-compressed)){
        heap_caps_free(art);return nullptr;
    }
    return art;
}
constexpr char tag[]="willow";
int64_t nowMs(){return esp_timer_get_time()/1000;}

void key(port::World &w){
    static int64_t down=-1;
    static bool held=false;
    if(!gpio_get_level(board::button)){
        if(down<0){down=w.now;held=false;}
        if(!held && w.now-down>=1000){
            held=true;
            w.chooseVoice(false);
            board::muteMicrophone(w);
            w.cancelTouch();
            if(!w.blocked())w.change(port::Page::Home);
            w.message("Microphone off");
        }
    }else if(down>=0){
        if(!held && w.now-down>40){
            w.cancelTouch();
            w.flip=!w.flip;
            w.dirty=true;
        }
        down=-1;
    }
}
void report(const port::World &w,unsigned frames){
    ESP_LOGI(tag,"Health up=%" PRId64 "s frames=%u touch=%d codec=%d store=%d voice=%d rx=%d wifi=%d heap=%u/%u stack=%u",
        w.now/1000,frames,int(w.hw.touch),int(w.hw.codec),int(w.hw.store),
        int(board::voiceReady()),int(board::captureRunning()),int(w.hw.online),
        unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
        unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
        unsigned(uxTaskGetStackHighWaterMark(nullptr)));
}
}

extern "C" void app_main(){
    using namespace board;
    muteAmp();
    gpio_set_direction(button,GPIO_MODE_INPUT);
    gpio_set_pull_mode(button,GPIO_PULLUP_ONLY);
    gpio_set_level(bl,0);
    gpio_set_direction(bl,GPIO_MODE_OUTPUT);
    static port::World w;
    uint32_t bytes=0;
    esp_flash_get_size(nullptr,&bytes);
    auto *frame=static_cast<port::Color*>(heap_caps_malloc(port::framePixels*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    ESP_LOGI(tag,"Willow local start. Flash %u MiB RAM %u MiB. Mic off.",unsigned(bytes>>20),unsigned(esp_psram_get_size()>>20));
    if(displayInit()!=ESP_OK){ESP_LOGE(tag,"Panel init failed");return;}
    const auto *art=unpackArt();
    if(!frame||!art||bytes!=(16u<<20)){
        ESP_LOGE(tag,"Board or assets do not match this build");
        errorDisplay();return;
    }
    const bool settings=initPreferences(w);
    if(busInit()==ESP_OK){
        w.hw.codec=initSound(w);
        w.hw.touch=startTouch();
    }
    // initSound only enables TX. A restored mic remains gated by the
    // recognizer's readiness and the same privacy checks as a fresh tap.
    if(!w.hw.codec||!w.hw.touch)w.voice=false;
    w.hw.mic=w.voice?port::Mic::Starting:port::Mic::Off;
    ESP_LOGI(tag,"Voice resume=%d, input starts idle",int(w.voice));
    w.pal.seed(esp_random());
    if(w.giftQueued){w.now=nowMs();w.welcome();}
    w.advance(nowMs());
    ESP_LOGI(tag,"Welcome pending=%d, Pacific default=%d",int(w.giftQueued),int(w.autoZone));
    if(!settings)w.message("Settings memory unavailable");
    else if(!w.hw.codec)w.message("Sound unavailable");
    auto *prior=static_cast<port::Color*>(heap_caps_malloc(port::framePixels*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    port::Pages pages;
    const auto started=esp_timer_get_time();
    pages.render(w,art,frame,prior);
    const auto drawn=esp_timer_get_time();
    uint32_t crc=esp_rom_crc32_le(0,reinterpret_cast<uint8_t*>(frame),port::framePixels*2);
    const auto sending=esp_timer_get_time();
    if(show(frame,w.flip)!=ESP_OK){ESP_LOGE(tag,"First frame failed");errorDisplay();return;}
    ESP_LOGI(tag,"Page slides=%d. First paint %d us, panel transfer %d us",
             int(prior!=nullptr),int(drawn-started),int(esp_timer_get_time()-sending));
    backlight(w.brightness);
    int light=w.brightness;
    ESP_LOGI(tag,"Panel OK first frame %08" PRIx32 " 480x320 settings=%d touch=%d codec=%d notes=%d",
             crc,int(settings),int(w.hw.touch),int(w.hw.codec),int(w.hw.store));
    initNetwork(w);
    if(w.hw.codec)startVoice();
    int64_t nextLog=0;
    unsigned frames=1;
    for(;;){
        w.advance(nowMs());
        pollTouch(w);
        key(w);
        networkLoop(w);
        soundLoop(w);
        radioLoop(w);
        updatePreferences(w);
        int desired=w.bedside()?1:w.brightness;
        if(pages.render(w,art,frame,prior)){
            // Count motion from the first visible frame. A complex initial
            // paint or a busy network loop must not shorten the transition.
            if(pages.began==w.now)pages.began=nowMs();
            if(show(frame,w.flip,prior,pages.slide)==ESP_OK){
                ++frames;
                if(light!=desired){backlight(desired);light=desired;}
            }else{ESP_LOGE(tag,"Frame transfer failed");wait(150);w.dirty=true;}
        }
        if(w.now>=nextLog){
            report(w,frames);
            nextLog=w.now+(w.now<32000?5000:60000);
        }
        wait(pages.active()?1:8);
    }
}
