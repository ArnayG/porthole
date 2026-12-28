// The release uses the ESP radio. QEMU has no 2.4 GHz peripheral, so supply
// a minimal controller at the VHCI boundary. All NimBLE host code runs on
// the emulated S3. Stop at advertising. No peers or pairing keys are used.
#include "s3_io.hpp"
#include "esp_random.h"

namespace {
esp_vhci_host_callback_t callbacks{};
std::atomic<bool> onAir{false};
std::atomic<unsigned> starts{0},stops{0},commands{0};
bool service=false,name=false;
}
extern "C" {
esp_err_t __wrap_esp_bt_controller_init(esp_bt_controller_config_t*){return ESP_OK;}
esp_err_t __wrap_esp_bt_controller_enable(esp_bt_mode_t mode){
    CHECK(mode==ESP_BT_MODE_BLE);
    return ESP_OK;
}
esp_err_t __wrap_esp_vhci_host_register_callback(const esp_vhci_host_callback_t *cb){
    callbacks=*cb;
    return ESP_OK;
}
bool __wrap_esp_vhci_host_check_send_available(){return true;}
void __wrap_esp_vhci_host_send_packet(uint8_t *data,uint16_t length){
    CHECK(length>=4 && data[0]==1 && length==4+data[3]);
    const int cmd=data[1]+(int(data[2])<<8);
    ++commands;
    // Bluetooth HCI Command Complete event, including one command credit
    // and a success status. The tail depends on the command.
    uint8_t event[100]={4,0x0e,4,1,data[1],data[2],0};
    auto *r=event+7;
    unsigned count=0;
    switch(cmd){
    case 0x1001: // controller version
        r[0]=9;r[3]=9;count=8;break;
    case 0x1002: count=64;break; // optional commands
    case 0x1003: r[4]=0x40;count=8;break; // LE supported
    case 0x1009: for(int i=0;i<6;i++)r[i]=i+1;count=6;break;
    case 0x2002: r[0]=251;r[2]=8;count=3;break;
    case 0x2003: r[0]=1;count=8;break;
    case 0x2007: count=1;break;
    case 0x200f: r[0]=4;count=1;break;
    case 0x2018: count=8;esp_fill_random(r,8);break;
    case 0x202a: r[0]=4;count=1;break;
    case 0x2008:{ // Advertising data, AD type 0x07, one complete UUID
        constexpr uint8_t expected[]={17,7,13,142,113,179,64,121,72,159,246,65,19,114,3,180,206,27};
        CHECK(length==36 && data[4]<=31);
        for(unsigned i=0;i+sizeof expected<=data[4];i++)
            if(!memcmp(data+5+i,expected,sizeof expected))service=true;
        CHECK(service);
        break;
    }
    case 0x2009:
        CHECK(length==36 && data[4]<=31);
        name=data[4]>=15&&data[5]==14&&data[6]==9&&!memcmp(data+7,"Porthole ",9);
        CHECK(name);
        break;
    case 0x200a:
        CHECK(length==5);
        if(data[4]){CHECK(name&&service&&!onAir);onAir=true;++starts;}
        else if(onAir){onAir=false;++stops;}
        break;
    default:break; // reset, masks, address type and advertising intervals
    }
    event[2]+=count;
    callbacks.notify_host_send_available();
    CHECK(callbacks.notify_host_recv(event,7+count)==0);
}
} // extern C
extern "C" void observe(port::World &w){
    CHECK(ampOn&&w.hw.touch&&w.hw.codec&&frames<400);
    CHECK(!w.hw.audioError && w.hw.ramMB==8 && w.hw.flashMB==16);
    static int stage=0,at=0;
    if(stage==0){
        CHECK(!onAir&&!commands);
        w.requested=port::Route::Bluetooth;stage++;
    }else if(stage==1&&onAir){
        CHECK(ble_gap_adv_active() && ble_hs_synced());
        CHECK(w.hw.live==port::Route::Bluetooth&&!w.hw.connected);
        printf("RIG actual NimBLE startup and service announcement OK, host stack and PSRAM allocated\n");
        w.requested=port::Route::Local;stage++;
    }else if(stage==2&&!onAir){
        CHECK(!ble_gap_adv_active());
        w.requested=port::Route::USB;stage++;
    }else if(stage==3&&mounted){
        CHECK(!onAir);
        w.requested=port::Route::Local;stage++;
    }else if(stage==4&&!mounted){
        w.requested=port::Route::Bluetooth;stage++;
    }else if(stage==5&&onAir){
        at=frames;stage++;
    }else if(stage==6&&frames>unsigned(at+8)){
        CHECK(onAir);
        w.requested=port::Route::Local;stage++;
    }else if(stage==7&&!onAir){
        CHECK(starts==2&&stops==2);
        printf("RIG PASS %u HCI commands, 2 advertising cycles, free internal %u, free PSRAM %u\n",
            commands.load(),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
            unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
        fflush(stdout);for(;;)wait(100);
    }
}
