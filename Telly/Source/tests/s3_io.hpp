// ESP-IDF integration test only. The release component never builds this file.
// QEMU supplies S3 CPUs, flash, OPI RAM, timers, UART and FreeRTOS scheduling.
// Intercept unsupported devices at their ESP-IDF boundary. Never flash the rig.
#pragma once
#include "audio.hpp"
#include "driver/i2s_std.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "esp_rom_crc.h"
#include "board.hpp"
#include "voice.hpp"
#include "test_input.hpp"
#include "mixer.hpp"
#include "esp_aec.h"
extern const uint8_t airFixture[] asm("_binary_interrupt_ima_start");
extern const uint8_t airEnd[] asm("_binary_interrupt_ima_end");
extern const uint8_t wakeFixture[] asm("_binary_test_input_bin_start");

#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
#define CHECK(expr) do { if(!(expr)){printf("RIG FAIL line %d %s\n",__LINE__,#expr);fflush(stdout);abort();} } while(0)
using board::wait;
unsigned regs=0, row=0, frames=0, displayCRC=0, pixelCRC=0, duty=0;
bool acquired=false, pending=false;
const uint8_t *dma=nullptr;
const void *lastBuffer=nullptr;
uint16_t *lcd=nullptr;
int phase=0;
uint8_t es[256]{};
bool heldLow=false,released=false,ampOff=false,ampOn=false,clocks=false;
std::atomic<unsigned> contact{0}, samples{0}, audible{0}, fromUSB{0};
bool bootPressed=false;
std::atomic<int> commandSample{-1};
std::atomic<unsigned> mirrored{0};
i2s_isr_callback_t postDac=nullptr;
unsigned snapshot=0;

}

extern "C" {
// Generated declarations use decltype of the real SDK prototypes.
#include "api.inc"

esp_err_t __wrap_ledc_timer_config(const ledc_timer_config_t *timer){
    CHECK(timer->duty_resolution==LEDC_TIMER_10_BIT && timer->freq_hz>18000);
    return ESP_OK;
}
esp_err_t __wrap_ledc_channel_config(const ledc_channel_config_t *cfg){
    CHECK(cfg->gpio_num==41 && cfg->duty==0);
    return ESP_OK;
}
esp_err_t __wrap_ledc_set_duty(ledc_mode_t,ledc_channel_t,uint32_t value){
    CHECK(frames && value>0 && value<=1023);duty=value;return ESP_OK;
}
esp_err_t __wrap_ledc_update_duty(ledc_mode_t,ledc_channel_t){return ESP_OK;}
esp_err_t __wrap_spi_bus_initialize(spi_host_device_t port,const spi_bus_config_t *b,spi_dma_chan_t chan){
    CHECK(port==SPI2_HOST && chan==SPI_DMA_CH_AUTO && b->sclk_io_num==12);
    CHECK(b->data0_io_num==11 && b->data1_io_num==13 && b->data2_io_num==14 && b->data3_io_num==9);
    CHECK(b->max_transfer_sz>=10240 && (b->flags&SPICOMMON_BUSFLAG_QUAD));
    lcd=static_cast<uint16_t*>(heap_caps_malloc(307200,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    CHECK(lcd);return ESP_OK;
}
esp_err_t __wrap_spi_bus_add_device(spi_host_device_t id,const spi_device_interface_config_t *cfg,spi_device_handle_t *handle){
    CHECK(id==SPI2_HOST && cfg->mode==0 && cfg->spics_io_num==10);
    CHECK(cfg->clock_speed_hz==40000000 && (cfg->flags&SPI_DEVICE_HALFDUPLEX));
    *handle=reinterpret_cast<spi_device_handle_t>(lcd);return ESP_OK;
}
esp_err_t __wrap_spi_device_acquire_bus(spi_device_handle_t,TickType_t){
    CHECK(!acquired && regs==63 && displayCRC==0x222e7465 && phase==0);
    acquired=true;return ESP_OK;
}
esp_err_t __wrap_spi_device_polling_transmit(spi_device_handle_t,spi_transaction_t *base){
    auto t=reinterpret_cast<spi_transaction_ext_t*>(base);
    CHECK(!pending && t->command_bits==8 && t->address_bits==24 && base->cmd==2);
    CHECK(base->flags==(SPI_TRANS_VARIABLE_CMD|SPI_TRANS_VARIABLE_ADDR));
    const uint8_t *p=static_cast<const uint8_t*>(base->tx_buffer);
    uint8_t cmd=base->addr>>8,n=base->length/8;
    CHECK(base->addr==(uint32_t(cmd)<<8) && n<=16 && n*8==base->length);
    CHECK(!n || (p && esp_ptr_dma_capable(p)));
    if(!acquired){
        uint8_t step[]={cmd,n};regs++;
        displayCRC=esp_rom_crc32_le(displayCRC,step,2);
        if(n)displayCRC=esp_rom_crc32_le(displayCRC,p,n);
    }else{
        CHECK(n==4);
        int a=(p[0]<<8)+p[1],b=(p[2]<<8)+p[3];
        if(phase==0)CHECK(cmd==0x2a && a==0 && b==319);
        else CHECK(phase==1 && cmd==0x2b && a==int(row) && b==int(row)+15);
        phase++;
    }
    return ESP_OK;
}
esp_err_t __wrap_spi_device_polling_start(spi_device_handle_t,spi_transaction_t *base,TickType_t){
    auto t=reinterpret_cast<spi_transaction_ext_t*>(base);
    CHECK(acquired && !pending && phase==2 && row<480);
    CHECK(t->command_bits==8 && t->address_bits==24 && base->cmd==0x32 && base->addr==0x3c00);
    CHECK(base->flags==(SPI_TRANS_VARIABLE_CMD|SPI_TRANS_VARIABLE_ADDR|SPI_TRANS_MODE_QIO));
    CHECK(base->length==10240*8 && esp_ptr_dma_capable(base->tx_buffer));
    dma=static_cast<const uint8_t*>(base->tx_buffer);
    CHECK(dma!=lastBuffer);lastBuffer=dma;
    pixelCRC=esp_rom_crc32_le(0,dma,10240);pending=true;return ESP_OK;
}
esp_err_t __wrap_spi_device_polling_end(spi_device_handle_t,TickType_t){
    CHECK(pending && pixelCRC==esp_rom_crc32_le(0,dma,10240));
    if(!frames)for(unsigned i=0;i<5120;i++)
        lcd[(i%320)*480+(479-row-i/320)]=uint16_t((dma[i*2]<<8)+dma[2*i+1]);
    pending=false;row+=16;phase=0;return ESP_OK;
}
void __wrap_spi_device_release_bus(spi_device_handle_t){
    CHECK(acquired && !pending && row==480 && !phase);
    if(!frames){
        CHECK(esp_rom_crc32_le(0,reinterpret_cast<uint8_t*>(lcd),307200)!=0);
        printf("RIG LCD 63 init commands, 30 QSPI strips, reconstructed first frame OK\n");
        free(lcd);lcd=nullptr;
    }
    frames++;row=0;acquired=false;
}

esp_err_t __real_gpio_set_level(gpio_num_t,uint32_t);
int __real_gpio_get_level(gpio_num_t);
int __wrap_gpio_get_level(gpio_num_t pin){
    return pin==GPIO_NUM_0?int(!bootPressed):__real_gpio_get_level(pin);
}
esp_err_t __wrap_gpio_set_level(gpio_num_t pin,uint32_t level){
    if(pin==GPIO_NUM_48){if(!level)heldLow=true;else released=heldLow;}
    if(pin==GPIO_NUM_1){
        if(level)ampOff=true;
        else {CHECK(ampOff && clocks && es[0x13]==0x10 && es[0x32]==0xb7);ampOn=true;}
    }
    return __real_gpio_set_level(pin,level);
}
esp_err_t __wrap_i2c_new_master_bus(const i2c_master_bus_config_t *b,i2c_master_bus_handle_t *out){
    CHECK(heldLow && b->sda_io_num==38 && b->scl_io_num==39);
    *out=reinterpret_cast<i2c_master_bus_handle_t>(1);return ESP_OK;
}
esp_err_t __wrap_i2c_master_bus_reset(i2c_master_bus_handle_t){return ESP_OK;}
esp_err_t __wrap_i2c_master_bus_add_device(i2c_master_bus_handle_t,const i2c_device_config_t *cfg,i2c_master_dev_handle_t *out){
    CHECK(cfg->scl_speed_hz==400000 && (cfg->device_address==0x18 || cfg->device_address==0x55));
    *out=reinterpret_cast<i2c_master_dev_handle_t>(cfg->device_address);
    return ESP_OK;
}
esp_err_t __wrap_i2c_master_transmit(i2c_master_dev_handle_t dev,const uint8_t *p,size_t n,int){
    CHECK(released && uintptr_t(dev)==0x18 && n==2 && clocks && ampOff);
    es[p[0]]=p[1];return ESP_OK;
}
esp_err_t __wrap_i2c_master_transmit_receive(i2c_master_dev_handle_t dev,const uint8_t *p,size_t n,uint8_t *out,size_t len,int){
    if(uintptr_t(dev)==0x18){
        CHECK(n==1 && len==1);out[0]=es[p[0]];return ESP_OK;
    }
    CHECK(released && uintptr_t(dev)==0x55 && n==2 && p[0]==0);
    memset(out,0,len);
    if(p[1]==5){
        CHECK(len==5);uint8_t data[]={1,64,1,224,5};memcpy(out,data,len);
    }else if(p[1]==16){
        CHECK(len==1);snapshot=contact.load();out[0]=snapshot?8:0;
    }else if(p[1]==9){CHECK(len==1);out[0]=5;}
    else{
        CHECK(p[1]==20 && len==35 && snapshot);
        const int u=(snapshot-1)/480,v=479-(snapshot-1)%480;
        uint8_t *s=out+7; // use slot 1, leaving slot 0 inactive
        s[0]=0x80|(u>>8);s[1]=u;s[2]=v>>8;s[3]=v;
    }
    return ESP_OK;
}


// The QEMU CPU lacks ESP-SR's optimized DSP instructions. Use injected
// clean speech here. Real echo processing has its own silent S3 boot test.
aec_handle_t* __wrap_aec_create(int rate,int length,int channels,aec_mode_t mode){
    CHECK(rate==16000 && length==4 && channels==1 && mode==AEC_MODE_SR_LOW_COST);
    return reinterpret_cast<aec_handle_t*>(2);
}
int __wrap_aec_get_chunksize(const aec_handle_t*){return 512;}
void __wrap_aec_destroy(aec_handle_t*){}
void __wrap_aec_process(const aec_handle_t*,int16_t *input,int16_t *ref,int16_t *result){
    CHECK(!(uintptr_t(input)%16)&&!(uintptr_t(ref)%16)&&!(uintptr_t(result)%16));
    for(int j=0;j<512;j++)if(ref[j]!=0){++mirrored;break;}
    std::memcpy(result,input,1024);
}
esp_err_t __wrap_i2s_channel_register_event_callback(i2s_chan_handle_t h,const i2s_event_callbacks_t *ev,void*){
    CHECK(uintptr_t(h)==1&&ev->on_sent!=nullptr);
    postDac=ev->on_sent;
    return ESP_OK;
}
esp_err_t __wrap_i2s_new_channel(const i2s_chan_config_t *cfg,i2s_chan_handle_t *out,i2s_chan_handle_t *input){
    CHECK(cfg->role==I2S_ROLE_MASTER && input && cfg->dma_frame_num==160);
    *out=reinterpret_cast<i2s_chan_handle_t>(1);
    *input=reinterpret_cast<i2s_chan_handle_t>(2);
    return ESP_OK;
}
esp_err_t __wrap_i2s_channel_init_std_mode(i2s_chan_handle_t,const i2s_std_config_t *fmt){
    CHECK(fmt->clk_cfg.sample_rate_hz==16000 && fmt->clk_cfg.mclk_multiple==I2S_MCLK_MULTIPLE_256);
    CHECK(fmt->slot_cfg.slot_mode==I2S_SLOT_MODE_STEREO && fmt->slot_cfg.data_bit_width==16);
    auto p=fmt->gpio_cfg;
    CHECK(p.mclk==17 && p.bclk==18 && p.ws==21 && p.dout==15 && p.din==16);
    return ESP_OK;
}
std::atomic<bool> inputOn{false};
std::atomic<int> countIn{0};
std::atomic<int> demoWake{-1};
esp_err_t __wrap_i2s_channel_enable(i2s_chan_handle_t h){
    if(uintptr_t(h)==1){clocks=true;return ESP_OK;}
    CHECK(!inputOn && clocks && es[0x14]==0x1a && es[0x17]!=0);
    inputOn=true;return ESP_OK;
}
esp_err_t __wrap_i2s_channel_disable(i2s_chan_handle_t h){
    CHECK(uintptr_t(h)==2 && inputOn);
    inputOn=false;return ESP_OK;
}
esp_err_t __wrap_i2s_channel_read(i2s_chan_handle_t h,void *buf,size_t size,size_t *read,uint32_t){
    CHECK(uintptr_t(h)==2 && inputOn && size==640);
    ++countIn;
    auto *p=static_cast<int16_t*>(buf);
    if(commandSample>=0){
        const int offset=commandSample.fetch_add(160)-12000;
        static willow::Ima fixture;
        if(offset<0)fixture={};
        for(int i=0;i<160;i++){
            int at=offset+i;
            p[i*2]=0;
            p[i*2+1]=at<0||at>=int(airEnd-airFixture)*2?0:fixture.read(airFixture,at)/3;
        }
    }else if(demoWake>=0){
        const int offset=demoWake.fetch_add(160)-8400;
        for(int i=0;i<160;i++){
            const int u=offset+i;
            p[i*2]=0;
            p[i*2+1]=u<0||u>=probes[0].bytes?0:words::decode[wakeFixture[u]]/3;
        }
    }else for(int i=0;i<160;i++)p[i*2]=p[i*2+1]=((i/16)%2?1600:-1600);
    *read=size;return ESP_OK;
}
esp_err_t __wrap_i2s_channel_write(i2s_chan_handle_t h,const void *buf,size_t size,size_t *written,uint32_t){
    CHECK(uintptr_t(h)==1 && size==640 && clocks);
    const auto *p=static_cast<const int16_t*>(buf);
    unsigned music=0;
    for(int i=0;i<160;i++){
        CHECK(p[i*2]==p[i*2+1]);music+=p[i*2]!=0;
    }
    i2s_event_data_t e{};e.dma_buf=const_cast<void*>(buf);e.size=size;
    CHECK(postDac && !postDac(h,&e,nullptr));
    audible+=music;samples+=160;
    *written=size;wait(10);return ESP_OK;
}
} // extern C
