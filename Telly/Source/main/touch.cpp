#include "board.hpp"
#include "touch_filter.hpp"
#include "esp_timer.h"
#include "esp_check.h"
#include "freertos/queue.h"
#include <atomic>

namespace board {
namespace {
i2c_master_bus_handle_t bus=nullptr;
i2c_master_dev_handle_t touch=nullptr;
QueueHandle_t messages=nullptr;
std::atomic<bool> online{false};
constexpr char tag[]="touch";

esp_err_t readTouch(uint16_t r,uint8_t *to,size_t n) {
    uint8_t address[]={uint8_t(r>>8),uint8_t(r)};
    // ST77922 uses a big-endian 16-bit register followed by a repeated START.
    return i2c_master_transmit_receive(touch,address,2,to,n,20);
}
bool identify(){
    uint8_t info[5]{};
    if(readTouch(0x0005,info,sizeof info)!=ESP_OK)return false;
    ESP_LOGI(tag,"0x55 reports %ux%u, %u slots",(info[0]<<8)|info[1],(info[2]<<8)|info[3],info[4]);
    return true;
}
bool scan(Sample &s){
    uint8_t flags=0,n=0,raw[7*10];
    if(readTouch(0x0010,&flags,1)!=ESP_OK)return false;
    s={0,0,false};
    if(!(flags&8))return true;
    if(readTouch(0x0009,&n,1)!=ESP_OK)return false;
    n=port::min(n,10);
    if(!n)return true;
    if(readTouch(0x0014,raw,n*7)!=ESP_OK)return false;
    s=touchReport(raw,n);
    return true;
}
void touchReader(void*){
    TouchFilter filter;
    Sample previous{};
    unsigned errors=0;
    for(;;){
        if(!online.load()){
            wait(1000);
            if(!identify())continue;
            online=true;errors=0;
        }
        Sample raw{};
        if(!scan(raw)){
            filter.missed();
            if(++errors>=8){
                online=false;
                filter.disconnect();
                if(previous.down){
                    const TouchEvent event{previous,true};
                    xQueueSend(messages,&event,portMAX_DELAY);
                    previous.down=false;
                }
            }
        }else{
            errors=0;
            const auto p=filter.update(uint32_t(esp_timer_get_time()/1000),raw);
            const bool edge=p.down!=previous.down;
            if(edge || (p.down && (p.x!=previous.x || p.y!=previous.y))){
                const TouchEvent event{p,false};
                // Keep every edge. Only coalesce moves if the queue fills.
                if(xQueueSend(messages,&event,edge?portMAX_DELAY:0)==pdTRUE)previous=p;
            }
        }
        wait(8);
    }
}
}
esp_err_t busInit(){
    gpio_set_direction(irq,GPIO_MODE_INPUT);
    gpio_set_direction(touchReset,GPIO_MODE_OUTPUT);
    gpio_set_level(touchReset,0);wait(100);
    i2c_master_bus_config_t cfg{};
    cfg.i2c_port=I2C_NUM_0;cfg.sda_io_num=data;cfg.scl_io_num=scl;
    cfg.clk_source=I2C_CLK_SRC_DEFAULT;cfg.glitch_ignore_cnt=7;cfg.flags.enable_internal_pullup=true;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&cfg,&bus),tag,"I2C bus");
    i2c_master_bus_reset(bus);
    gpio_set_level(touchReset,1);wait(120);
    return ESP_OK;
}
esp_err_t i2cDevice(uint8_t address,i2c_master_dev_handle_t *device){
    i2c_device_config_t cfg{};
    cfg.dev_addr_length=I2C_ADDR_BIT_LEN_7;cfg.device_address=address;cfg.scl_speed_hz=400000;
    return i2c_master_bus_add_device(bus,&cfg,device);
}
bool startTouch(){
    if(i2cDevice(stTouch,&touch)!=ESP_OK)return false;
    messages=xQueueCreate(32,sizeof(TouchEvent));
    if(!messages)return false;
    online=identify();
    if(xTaskCreatePinnedToCore(touchReader,"touch",3456,nullptr,4,nullptr,0)!=pdPASS)online=false;
    return online.load();
}
void pollTouch(port::World &world){
    world.hw.touch=online.load();
    TouchEvent event;
    while(messages && xQueueReceive(messages,&event,0)==pdTRUE){
        if(event.cancel){world.cancelTouch();continue;}
        const auto sample=event.point;
        auto pt=landscape(sample.x,sample.y,world.flip);
        world.touch(sample.down,pt.x,pt.y);
        if(world.request!=port::Request::None)break;
    }
}
}
