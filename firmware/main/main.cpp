#include "board.hpp"
#include "audio.hpp"
#include "paint.hpp"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_psram.h"
#include "esp_timer.h"
#include "esp_rom_crc.h"
#include <cinttypes>
#include <cstring>

namespace {
constexpr char tag[]="porthole";
extern const uint8_t artStart[] asm("_binary_atlas_bin_start");
extern const uint8_t artEnd[] asm("_binary_atlas_bin_end");

uint32_t millis(){return uint32_t(esp_timer_get_time()/1000);}
void buttonAction(port::World &w,uint32_t now){
    static bool held=false;
    static uint32_t start=0;
    bool down=gpio_get_level(board::button)==0;
    if(down&&!held)start=now;
    if(held&&!down){
        if(now-start>=1100){
            w.cancelTouch();
            if(w.view==port::View::Diagnostic)w.home();
            else{w.corner=0;w.change(port::View::Diagnostic);}
        }else if(now-start>=35){w.cancelTouch();w.flip=!w.flip;}
    }
    held=down;
}
}

extern "C" void app_main(){
    using namespace board;
    silenceAmp();
    gpio_set_direction(button,GPIO_MODE_INPUT);
    gpio_set_pull_mode(button,GPIO_PULLUP_ONLY);
    gpio_set_level(bl,0);
    gpio_set_direction(bl,GPIO_MODE_OUTPUT);

    // No NVS, filesystem, flash writes or mutable partitions. Art is embedded
    // directly in the checksummed app image. Only one RGB565 framebuffer.
    port::World w;
    uint32_t bytes=0;
    esp_flash_get_size(nullptr,&bytes);
    w.hw.flashMB=bytes>>20;
    w.hw.ramMB=esp_psram_is_initialized()?esp_psram_get_size()>>20:0;
    auto *frame=static_cast<port::Color*>(heap_caps_malloc(port::framePixels*sizeof(port::Color),
                                                    MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM));
    if(!frame || size_t(artEnd-artStart)!=pictures::size){
        ESP_LOGE(tag,"Check PSRAM and embedded atlas");
        if(displayInit()==ESP_OK)errorDisplay();
        return;
    }
    const uint8_t *art=artStart;
    // The OPI RAM is faster than QIO flash. Fall back to mapped flash if needed.
    if(w.hw.ramMB>=8){
        auto *copy=static_cast<uint8_t*>(heap_caps_malloc(pictures::size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(copy){memcpy(copy,art,pictures::size);art=copy;}
    }
    port::Canvas canvas(art,frame);
    // Compute the first frame before touching any external peripherals. Its
    // checksum can be compared with the preview over UART or in QEMU.
    port::paint(w,canvas);
    const uint32_t crc=esp_rom_crc32_le(0,reinterpret_cast<uint8_t*>(frame),
                                          port::framePixels*sizeof(port::Color));
    ESP_LOGI(tag,"First frame CRC32 %08" PRIx32 ", PSRAM %u MiB",crc,w.hw.ramMB);
    if(displayInit()!=ESP_OK){ESP_LOGE(tag,"QSPI setup failed");return;}
    int brightness=-1;
    if(show(frame,w.flip)==ESP_OK){
        backlight(w.light);brightness=w.light;
    }
    if(busInit()==ESP_OK){
        w.hw.codec=initSpeaker();
        w.hw.touch=startTouch();
    }
    ESP_LOGI(tag,"%u MB flash, %u MB PSRAM, touch %d, codec %d",
             w.hw.flashMB,w.hw.ramMB,w.hw.touch,w.hw.codec);

    uint32_t last=millis(),report=last;
    unsigned frames=0;
    for(;;){
        auto now=millis();
        w.hw.uptime=now/1000;
        w.advance(now-last);last=now;
        pollTouch(w);
        buttonAction(w,now);
        port::paint(w,canvas);
        if(show(frame,w.flip)!=ESP_OK){
            ESP_LOGE(tag,"Display transfer failed");
            wait(250);
        }else if(brightness!=w.light){
            backlight(w.light);brightness=w.light;
        }
        // Show the progress card before enabling a user-selected USB or Bluetooth route.
        soundLoop(w);
        frames++;
        if(now-report>=1000){
            w.hw.fps=(frames*1000+(now-report)/2)/(now-report);
            report=now;frames=0;
        }
        // Yield even on a slow frame so IDLE1 and the task watchdog can run.
        auto spent=millis()-now;
        wait(spent>=40?1:40-spent);
    }
}
