#include "board.hpp"
#include "st77922.hpp"
#include "driver/spi_master.h"
#include "driver/ledc.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include <cstring>

namespace board {
namespace {
constexpr char tag[]="panel";
constexpr int bytes=cols*strip*2;
spi_device_handle_t lcd=nullptr;
uint16_t* line[2];
alignas(4) uint8_t params[20];

esp_err_t reg(uint8_t cmd, const uint8_t *buf, unsigned n){
    if(n>sizeof params)return ESP_ERR_INVALID_SIZE;
    spi_transaction_ext_t t{};
    t.base.flags=SPI_TRANS_VARIABLE_CMD|SPI_TRANS_VARIABLE_ADDR;
    t.command_bits=8;t.address_bits=24;
    t.base.cmd=0x02;
    t.base.addr=uint32_t(cmd)<<8;
    if(n){
        memcpy(params,buf,n);
        t.base.length=n*8;t.base.tx_buffer=params;
    }
    return spi_device_polling_transmit(lcd,&t.base);
}
esp_err_t beginPixels(spi_transaction_ext_t &t,int row,uint16_t *buf){
    // Each transfer owns an independent address window, so CS can be released
    // between strips. The board's QSPI pixel opcode uses RAMWRC, even on strip 0.
    constexpr uint8_t colRange[]={0,0,1,63};
    int end=row+strip-1;
    uint8_t rowRange[]={uint8_t(row>>8),uint8_t(row),uint8_t(end>>8),uint8_t(end)};
    ESP_RETURN_ON_ERROR(reg(0x2a,colRange,4),tag,"CASET");
    ESP_RETURN_ON_ERROR(reg(0x2b,rowRange,4),tag,"RASET");
    t={};
    t.base.flags=SPI_TRANS_VARIABLE_CMD|SPI_TRANS_VARIABLE_ADDR|SPI_TRANS_MODE_QIO;
    t.command_bits=8;t.address_bits=24;
    t.base.cmd=0x32;t.base.addr=0x3c00;t.base.length=bytes*8;
    t.base.tx_buffer=buf;
    return spi_device_polling_start(lcd,&t.base,portMAX_DELAY);
}
}
esp_err_t displayInit(){
    ledc_timer_config_t timer{};
    timer.speed_mode=LEDC_LOW_SPEED_MODE;timer.timer_num=LEDC_TIMER_0;
    timer.duty_resolution=LEDC_TIMER_10_BIT;timer.freq_hz=19531;timer.clk_cfg=LEDC_AUTO_CLK;
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer),tag,"backlight timer");
    ledc_channel_config_t pwm{};
    pwm.gpio_num=bl;pwm.channel=LEDC_CHANNEL_0;pwm.timer_sel=LEDC_TIMER_0;
    pwm.speed_mode=LEDC_LOW_SPEED_MODE;
    ESP_RETURN_ON_ERROR(ledc_channel_config(&pwm),tag,"backlight");
    for(auto &s:line){
        s=static_cast<uint16_t*>(heap_caps_malloc(bytes,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL));
        if(!s)return ESP_ERR_NO_MEM;
    }
    spi_bus_config_t bus{};
    bus.sclk_io_num=sck;bus.data0_io_num=d0;bus.data1_io_num=d1;
    bus.data2_io_num=d2;bus.data3_io_num=d3;
    bus.data4_io_num=bus.data5_io_num=bus.data6_io_num=bus.data7_io_num=-1;
    bus.flags=SPICOMMON_BUSFLAG_MASTER|SPICOMMON_BUSFLAG_IOMUX_PINS|SPICOMMON_BUSFLAG_QUAD;
    bus.max_transfer_sz=bytes;
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO),tag,"QSPI");
    spi_device_interface_config_t device{};
    device.spics_io_num=selectPin;device.mode=0;
    device.flags=SPI_DEVICE_HALFDUPLEX;device.queue_size=1;
    device.clock_speed_hz=40000000;
    ESP_RETURN_ON_ERROR(spi_bus_add_device(SPI2_HOST,&device,&lcd),tag,"ST77922");
    // LCD_RESET shares CHIP_PU. There is no separate LCD GPIO to toggle.
    wait(150);
    for(const Init& r:panelInit){
        ESP_RETURN_ON_ERROR(reg(r.cmd,r.data,r.size),tag,"register 0x%x",r.cmd);
        if(r.waitMs)wait(r.waitMs);
    }
    return ESP_OK;
}
void backlight(int level){
    constexpr int duty[]={0,38,62,103,166,242,341,480,628,810,1023};
    ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,duty[port::clamp(level,0,10)]);
    ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
}

esp_err_t show(const uint16_t *frame,bool flipped,const uint16_t *prior,port::Slide slide){
    static_assert(port::Slide::strip==strip);
    ESP_RETURN_ON_ERROR(spi_device_acquire_bus(lcd,portMAX_DELAY),tag,"acquire bus");
    spi_transaction_ext_t t{};
    esp_err_t result=ESP_OK;
    for(int i=0;i<rows/strip;i++){
        auto *b=line[i&1];
        int row=i*strip;
        if(prior&&slide.distance){
            if(flipped)slide.pack<true>(b,prior,frame,row);
            else slide.pack<false>(b,prior,frame,row);
        }else if(flipped)transpose<true>(b,frame,row);
        else transpose<false>(b,frame,row);
        if(i)result=spi_device_polling_end(lcd,portMAX_DELAY);
        if(result!=ESP_OK)break;
        result=beginPixels(t,i*strip,b);
        if(result!=ESP_OK)break;
    }
    if(result==ESP_OK)result=spi_device_polling_end(lcd,portMAX_DELAY);
    spi_device_release_bus(lcd);
    return result;
}
void errorDisplay(){
    // A hardware mismatch must be diagnosable even without a PSRAM framebuffer.
    spi_transaction_ext_t t{};
    for(int row=0;row<rows;row+=strip){
        for(int i=0;i<cols*strip;i++)
            line[0][i]=((i%cols)/32+row/32)%2?0xe0fa:0x0010;
        if(beginPixels(t,row,line[0])!=ESP_OK)break;
        if(spi_device_polling_end(lcd,portMAX_DELAY)!=ESP_OK)break;
    }
    backlight(6);
}
}
