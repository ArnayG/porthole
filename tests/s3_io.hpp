// ESP-IDF integration test only. The release component never builds this file.
// QEMU supplies S3 CPUs, flash, OPI RAM, timers, UART and FreeRTOS scheduling.
// Intercept unsupported devices at their ESP-IDF boundary. Never flash the rig.
#pragma once
#include "audio.hpp"
#include "esp_bt.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_sm.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "driver/i2s_std.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "esp_rom_crc.h"
#include "tusb.h"
#include "usb_device_uac.h"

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
bool heldLow=false,released=false,ampOff=false,ampOn=false,clocks=false,mounted=false;
std::atomic<unsigned> contact{0}, samples{0}, audible{0}, fromLink{0}, fromUSB{0};
bool bootPressed=false;
unsigned snapshot=0;
uac_device_config_t host{};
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
        CHECK(esp_rom_crc32_le(0,reinterpret_cast<uint8_t*>(lcd),307200)==0x31b5d598);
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
        else {CHECK(ampOff && clocks && es[0x13]==0x10 && es[0x32]==0xb3);ampOn=true;}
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

esp_err_t __wrap_i2s_new_channel(const i2s_chan_config_t *cfg,i2s_chan_handle_t *out,i2s_chan_handle_t *input){
    CHECK(cfg->role==I2S_ROLE_MASTER && !input && cfg->dma_frame_num==240);
    *out=reinterpret_cast<i2s_chan_handle_t>(1);return ESP_OK;
}
esp_err_t __wrap_i2s_channel_init_std_mode(i2s_chan_handle_t,const i2s_std_config_t *fmt){
    CHECK(fmt->clk_cfg.sample_rate_hz==48000 && fmt->clk_cfg.mclk_multiple==I2S_MCLK_MULTIPLE_256);
    CHECK(fmt->slot_cfg.slot_mode==I2S_SLOT_MODE_STEREO && fmt->slot_cfg.data_bit_width==16);
    auto p=fmt->gpio_cfg;
    CHECK(p.mclk==17 && p.bclk==18 && p.ws==21 && p.dout==15 && int(p.din)==-1);
    return ESP_OK;
}
esp_err_t __wrap_i2s_channel_enable(i2s_chan_handle_t){clocks=true;return ESP_OK;}
esp_err_t __wrap_i2s_channel_write(i2s_chan_handle_t,const void *buf,size_t size,size_t *written,uint32_t){
    CHECK(size==960 && clocks);
    const auto *p=static_cast<const int16_t*>(buf);
    unsigned music=0,bleCount=0,usb=0;
    for(int i=0;i<240;i++){
        int s=p[i*2];
        CHECK(s==p[i*2+1]);
        music+=s!=0;bleCount+=s==8000;usb+=s==-6000;
    }
    audible+=music;fromLink+=bleCount;fromUSB+=usb;samples+=240;
    *written=size;wait(5);return ESP_OK;
}

esp_err_t __wrap_uac_device_init(uac_device_config_t *cfg){
    CHECK(cfg->output_cb && !cfg->input_cb && cfg->set_mute_cb && cfg->set_volume_cb);
    // Call the actual UAC2 descriptor selected by the product linker.
    auto *d=tud_descriptor_configuration_cb(0);
    CHECK(d && d[0]==9 && d[1]==2 && d[4]==2 && d[7]==0x80 && d[8]==250);
    CHECK(!tud_descriptor_configuration_cb(1));
    unsigned size=d[2]+d[3]*256U;
    CHECK(size==TUD_CONFIG_DESC_LEN+TUD_AUDIO_DEVICE_DESC_LEN);
    unsigned endpoints=0;
    for(unsigned at=0;at<size;){
        const auto *p=d+at;
        CHECK(size-at>=2 && p[0]>=2 && at+p[0]<=size);
        if(p[1]==5){
            CHECK(p[0]==7);
            unsigned bytes=p[4]+p[5]*256U;
            if(p[2]==0x01 && p[3]==0x05 && bytes==196)endpoints|=1;
            else if(p[2]==0x81 && p[3]==0x11 && bytes==4)endpoints|=2;
            else CHECK(false);  // No microphone endpoint.
        }
        at+=p[0];
    }
    CHECK(endpoints==3);
    printf("RIG USB speaker descriptor OK, 500 mA, stereo OUT and feedback only\n");
    host=*cfg;mounted=true;return ESP_OK;
}
bool __wrap_tud_mounted(){return mounted;}
bool __wrap_tud_connect(){mounted=true;return true;}
bool __wrap_tud_disconnect(){mounted=false;return true;}

} // extern C
