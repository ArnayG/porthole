// ESP-IDF integration test only. The release component never builds this file.
// QEMU supplies S3 CPUs, flash, OPI RAM, timers, UART and FreeRTOS scheduling.
// Intercept unsupported devices at their ESP-IDF boundary. Never flash the rig.
#include "audio.hpp"
#include "bootloader_random.h"
#include "driver/i2s_std.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_memory_utils.h"
#include "esp_rom_crc.h"
#include "esp_wifi.h"
#include "lwip/sockets.h"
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
bool heldLow=false,released=false,ampOff=false,ampOn=false,clocks=false,radio=false,mounted=false;
std::atomic<unsigned> contact{0}, samples{0}, audible{0}, fromWeb{0}, fromUSB{0};
std::atomic<bool> streamDone{false};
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
        CHECK(esp_rom_crc32_le(0,reinterpret_cast<uint8_t*>(lcd),307200)==0x75ede1aa);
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
    unsigned music=0,web=0,usb=0;
    for(int i=0;i<240;i++){
        int s=p[i*2];
        CHECK(s==p[i*2+1]);
        music+=s!=0;web+=s==8000;usb+=s==-6000;
    }
    audible+=music;fromWeb+=web;fromUSB+=usb;samples+=240;
    *written=size;wait(5);return ESP_OK;
}

esp_err_t __wrap_uac_device_init(uac_device_config_t *cfg){
    CHECK(cfg->output_cb && !cfg->input_cb && cfg->set_mute_cb && cfg->set_volume_cb);
    host=*cfg;mounted=true;return ESP_OK;
}
bool __wrap_tud_mounted(){return mounted;}
bool __wrap_tud_connect(){mounted=true;return true;}
bool __wrap_tud_disconnect(){mounted=false;return true;}

void __wrap_bootloader_random_enable(){}
void __wrap_bootloader_random_disable(){}
esp_netif_t *__wrap_esp_netif_create_default_wifi_ap(){return reinterpret_cast<esp_netif_t*>(1);}
esp_err_t __wrap_esp_wifi_init(const wifi_init_config_t *cfg){CHECK(!cfg->nvs_enable);return ESP_OK;}
esp_err_t __wrap_esp_wifi_set_storage(wifi_storage_t mode){CHECK(mode==WIFI_STORAGE_RAM);return ESP_OK;}
esp_err_t __wrap_esp_wifi_set_mode(wifi_mode_t mode){CHECK(mode==WIFI_MODE_AP);return ESP_OK;}
esp_err_t __wrap_esp_wifi_set_config(wifi_interface_t itf,wifi_config_t *cfg){
    CHECK(itf==WIFI_IF_AP && cfg->ap.max_connection==1 && cfg->ap.authmode==WIFI_AUTH_WPA2_PSK);
    CHECK(cfg->ap.ssid_len==13 && strlen(reinterpret_cast<const char*>(cfg->ap.password))==10);
    return ESP_OK;
}
esp_err_t __wrap_esp_wifi_start(){CHECK(!radio);radio=true;return ESP_OK;}
esp_err_t __wrap_esp_wifi_stop(){CHECK(radio);radio=false;return ESP_OK;}
esp_err_t __wrap_esp_wifi_ap_get_sta_list(wifi_sta_list_t *list){CHECK(radio);list->num=1;return ESP_OK;}
} // extern C

namespace {
// Only the radio is a stand-in. Send real HTTP to the IDF server on lwIP's
// loopback inside the emulated chip. No host network adapter is attached.
int openClient(){
    int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    CHECK(fd>=0);
    timeval timeout{2,0};
    CHECK(!setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout));
    sockaddr_in ip{};
    ip.sin_family=AF_INET;ip.sin_port=htons(80);ip.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    CHECK(!connect(fd,reinterpret_cast<sockaddr*>(&ip),sizeof ip));
    return fd;
}
void http(const char *path,bool invalidOrigin=false,int client=-1,int blockSize=4096){
    const bool get=!strcmp(path,"/");
    int bytes=!strcmp(path,"/chunk")?2*blockSize:0;
    const int fd=client<0?openClient():client;
    char header[420];
    int n=snprintf(header,sizeof header,
        "%s %s HTTP/1.1\r\nHost: 192.168.4.1\r\nOrigin: http://%s\r\nX-Porthole: 1\r\n"
        "Content-Type: application/octet-stream\r\nContent-Length: %d\r\nConnection: %s\r\n\r\n",
        get?"GET":"POST",path,invalidOrigin?"example.invalid":"192.168.4.1",bytes,
        client<0?"close":"keep-alive");
    CHECK(send(fd,header,n,0)==n);
    if(bytes){
        static int16_t block[4096];
        for(auto &sample:block)sample=16000;
        CHECK(send(fd,block,bytes,0)==bytes);
    }
    constexpr int capacity=23000;
    auto data=static_cast<char*>(heap_caps_calloc(1,capacity,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    CHECK(data);
    char *body=nullptr;
    int used=0;
    for(;;){
        int r=recv(fd,data+used,capacity-used-1,0);
        if(r<=0)printf("RIG HTTP %s fd=%d rejected=%d recv=%d errno=%d bytes=%d\n",
                        path,fd,int(invalidOrigin),r,errno,used);
        CHECK(r>0);used+=r;
        body=strstr(data,"\r\n\r\n");
        if(!body)continue;
        body+=4;
        auto len=strstr(data,"Content-Length: ");
        CHECK(len);
        if(used-(body-data)>=atoi(len+16))break;
    }
    CHECK(strstr(data,invalidOrigin?"400 Bad Request":"200 OK"));
    if(get)CHECK(strstr(body,"Now spinning") && strstr(body,"Speaker check.wav"));
    else if(!invalidOrigin)CHECK(atoi(body)>=0 && atoi(body)<=32768);
    free(data);
    if(client<0)close(fd);
}
void streamClient(void*){
    // Deliberately end one sample shy of a full I2S write to distinguish
    // padding a local file with silence from USB clock rate adjustment.
    constexpr unsigned blocks=30,tail=239,total=4096*blocks+tail;
    const int fd=openClient();
    http("/stop",false,fd);
    fromWeb=0;
    for(unsigned i=0;i<blocks;i++)http("/chunk",false,fd);
    http("/chunk",false,fd,tail);
    for(int i=0;i<500 && fromWeb<total;i++)wait(5);
    wait(50);
    printf("RIG sent %u audio samples while playing, received %u\n",total,fromWeb.load());
    CHECK(fromWeb==total);
    http("/stop",false,fd);close(fd);
    streamDone=true;
    vTaskDelete(nullptr);
}
void testServer(const port::World &w){
    CHECK(radio && w.hw.connected && w.hw.live==port::Route::Wifi && w.hw.codes[0].size==29);
    http("/");http("/stop",true);http("/stop");
    fromWeb=0;
    http("/chunk");http("/chunk");http("/chunk");
    for(int i=0;i<200 && fromWeb<4000;i++)wait(5);
    CHECK(fromWeb>=4000);
    http("/stop");
    printf("RIG HTTP served player, checked origin, played PCM and stopped\n");
}
void testCable(const port::World &w){
    CHECK(!radio && mounted && w.hw.connected && w.hw.live==port::Route::USB);
    static int16_t stereo[2400];
    for(int i=0;i<2400;i++)stereo[i]=i%2?-4000:-20000;
    wait(85);
    auto push=[](){
        CHECK(host.output_cb(reinterpret_cast<uint8_t*>(stereo),sizeof stereo,host.cb_ctx)==ESP_OK);
    };
    fromUSB=0;host.set_mute_cb(1,host.cb_ctx);push();wait(80);CHECK(!fromUSB);
    host.set_volume_cb(100,host.cb_ctx);host.set_mute_cb(0,host.cb_ctx);push();
    for(int i=0;i<100 && fromUSB<900;i++)wait(5);
    CHECK(fromUSB>=900);
    printf("RIG UAC callbacks, mute, volume, downmix and I2S samples OK\n");
}
}

extern "C" void observe(port::World &w){
    using V=port::View;
    CHECK(ampOn && w.hw.touch && w.hw.codec && duty && samples>0);
    CHECK(frames<440 && !w.hw.audioError && w.hw.ramMB==8 && w.hw.flashMB==16);
    enum Check {None,Wave,Plane,Corners,Page,Stopped,Cable,USBHome,Stream,Steer,Pause,Orbit};
    struct Tap {int x,y; V after; Check check=None;};
    constexpr Tap steps[]={
        {240,137,V::Window,Wave},{451,282,V::Window,Plane},{25,285,V::Settings},{336,210,V::Diagnostic},
        {17,17,V::Diagnostic},{445,20,V::Diagnostic},{28,292,V::Diagnostic},{452,288,V::Diagnostic},
        {163,235,V::Diagnostic},{310,235,V::Window,Corners},{352,287,V::Sound},{108,207,V::Wireless,Page},
        {139,250,V::Sound,Stopped},{311,212,V::Cable,Cable},{322,247,V::Window,USBHome},{350,287,V::Sound},
        {333,214,V::Cable},{145,253,V::Sound,Stopped},{140,155,V::Sound},{137,211,V::Wireless,Page},
        {330,250,V::Window},{220,286,V::Games},{190,114,V::Brief},{315,254,V::Chase,Stream},
        {224,234,V::Chase,Steer},{445,25,V::Pause,Pause},{416,48,V::Window},{350,287,V::Sound},
        {135,211,V::Wireless},{129,245,V::Sound,Stopped},{420,43,V::Window},{448,281,V::Window,Orbit}
    };
    constexpr unsigned count=sizeof steps/sizeof steps[0];
    static unsigned i=0,activeFrames=0,buttonStart=0;
    static bool down=false;
    if(i==count){
        // Physical BOOT release should flip on a short press and open Board
        // check on a long press. The test invokes the actual debounce code.
        unsigned elapsed=w.now-buttonStart;
        if(elapsed<155)bootPressed=true;
        else if(elapsed<355)bootPressed=false;
        else if(elapsed<1720){CHECK(w.flip);bootPressed=true;}
        else if(elapsed<1920)bootPressed=false;
        else{
            CHECK(w.flip && w.view==V::Diagnostic);
            printf("RIG PASS %u contacts, %u frames, %u samples, free internal %u\n",
                   i,frames,samples.load(),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
            fflush(stdout);
            for(;;)wait(100);
        }
        return;
    }
    if(w.down){down=true;contact=0;return;}
    if(down){
        down=false;
        CHECK(w.view==steps[i].after);
        switch(steps[i].check){
        case Wave: CHECK(w.gesture);break;
        case Plane: CHECK(w.sky());break;
        case Corners:
            CHECK(w.corner==15 && audible>0);
            printf("RIG I2C panel, all four corners, gestures, task queues and ES8311 OK\n");
            break;
        case Page: testServer(w);break;
        case Cable: testCable(w);break;
        case USBHome: CHECK(mounted);break;
        case Stopped: CHECK(!mounted && !radio && w.hw.live==port::Route::Local);break;
        case Stream:
            CHECK(w.quiet && w.hw.live==port::Route::Wifi);
            CHECK(xTaskCreatePinnedToCore(streamClient,"http-client",6144,nullptr,3,nullptr,0)==pdPASS);
            break;
        case Steer: CHECK(w.aimY==23400);break;
        case Pause: CHECK(activeFrames>=5);break;
        case Orbit: CHECK(!w.sky());break;
        case None: break;
        }
        if(++i==count){buttonStart=w.now;return;}
    }
    if(steps[i].check==Pause && !streamDone){
        CHECK(w.view==V::Chase);
        if(w.hw.playing && w.hw.level>0)activeFrames++;
        return;
    }
    contact=1+steps[i].y*480+steps[i].x;
}
