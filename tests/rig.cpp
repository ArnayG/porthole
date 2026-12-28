#include "s3_io.hpp"
namespace {
bool radio=false;
std::atomic<bool> streamDone{false};
}
extern "C" {
// Stand in for the radio and SMP. Keep the actual GATT service definition,
// callbacks, ADPCM decoder, buffering, I2S task and touch UI from the image.
static ble_gap_event_fn *events=nullptr;
static const ble_gatt_chr_def *gatt=nullptr;
static char tv[24]{};
static unsigned reports=0;
static bool advertising=false;
esp_err_t __wrap_nimble_port_init(){return ESP_OK;}
void __wrap_ble_svc_gap_init(){}
void __wrap_ble_svc_gatt_init(){}
void __wrap_nimble_port_freertos_init(TaskFunction_t){
    CHECK(ble_hs_cfg.sm_sc && ble_hs_cfg.sm_mitm && !ble_hs_cfg.sm_bonding);
    CHECK(ble_hs_cfg.sm_io_cap==BLE_HS_IO_DISPLAY_ONLY);
    ble_hs_cfg.sync_cb();
}
int __wrap_ble_hs_util_ensure_addr(int){return 0;}
int __wrap_ble_hs_id_infer_auto(int,uint8_t *t){*t=0;return 0;}
int __wrap_ble_svc_gap_device_name_set(const char *name){
    CHECK(strlen(name)==13 && !strncmp(name,"Porthole ",9));strcpy(tv,name);return 0;
}
const char *__wrap_ble_svc_gap_device_name(){return tv;}
int __wrap_ble_gatts_count_cfg(const ble_gatt_svc_def *defs){
    CHECK(defs->type==BLE_GATT_SVC_TYPE_PRIMARY && !defs[1].type);return 0;
}
int __wrap_ble_gatts_add_svcs(const ble_gatt_svc_def *defs){
    gatt=defs->characteristics;
    CHECK(gatt[0].flags&BLE_GATT_CHR_F_WRITE_AUTHEN);
    CHECK(gatt[0].flags&BLE_GATT_CHR_F_WRITE_NO_RSP);
    CHECK(gatt[1].flags&BLE_GATT_CHR_F_READ_AUTHEN);
    CHECK(gatt[1].flags&BLE_GATT_CHR_F_NOTIFY);
    CHECK(!gatt[2].uuid);*gatt[1].val_handle=32;return 0;
}
int __wrap_ble_gap_adv_set_fields(const ble_hs_adv_fields *f){
    CHECK(f->num_uuids128==1 && f->uuids128_is_complete && f->uuids128->value[12]==3);return 0;
}
int __wrap_ble_gap_adv_rsp_set_fields(const ble_hs_adv_fields *f){
    CHECK(f->name_is_complete && f->name_len==13);return 0;
}
int __wrap_ble_gap_adv_start(uint8_t,const ble_addr_t*,int32_t,const ble_gap_adv_params *p,
                             ble_gap_event_fn *cb,void *){
    CHECK(p->conn_mode==BLE_GAP_CONN_MODE_UND && !radio && !advertising);
    events=cb;advertising=true;return 0;
}
int __wrap_ble_gap_adv_active(){return advertising;}
int __wrap_ble_gap_adv_stop(){advertising=false;return 0;}
int __wrap_ble_gap_terminate(uint16_t h,uint8_t){
    CHECK(radio&&h==1);
    ble_gap_event e{};e.type=BLE_GAP_EVENT_DISCONNECT;
    events(&e,nullptr);radio=false;return 0;
}
int __wrap_ble_gap_conn_find(uint16_t h,ble_gap_conn_desc *p){
    CHECK(radio&&h==1);p->sec_state.encrypted=1;p->sec_state.authenticated=1;return 0;
}
int __wrap_ble_gap_update_params(uint16_t,const ble_gap_upd_params *p){
    CHECK(p->itvl_min>=12 && p->itvl_max<=24);return 0;
}
int __wrap_ble_gap_set_data_len(uint16_t,uint16_t n,uint16_t){CHECK(n>=170);return 0;}
int __wrap_ble_sm_inject_io(uint16_t h,ble_sm_io *io){
    CHECK(h==1&&io->action==BLE_SM_IOACT_DISP&&io->passkey<1000000);return 0;
}
int __wrap_ble_hs_mbuf_to_flat(const os_mbuf *m,void *p,uint16_t size,uint16_t *n){
    if(m->om_len>size)return 1;
    memcpy(p,m->om_data,m->om_len);*n=m->om_len;return 0;
}
int __wrap_os_mbuf_append(os_mbuf *m,const void *p,uint16_t size){
    CHECK(size==12);memcpy(m->om_data,p,size);m->om_len=size;return 0;
}
void __wrap_ble_gatts_chr_updated(uint16_t handle){
    CHECK(radio&&handle==32);reports++;
}
} // extern C

namespace {
int access(uint8_t *bytes,uint16_t len,bool write=true){
    os_mbuf m{};m.om_len=len;m.om_data=bytes;
    ble_gatt_access_ctxt c{};c.om=&m;c.op=write?BLE_GATT_ACCESS_OP_WRITE_CHR:BLE_GATT_ACCESS_OP_READ_CHR;
    return gatt[!write].access_cb(1,write?31:32,&c,nullptr);
}
void send(unsigned total){
    uint8_t start[]={1,42},status[12]{},end[]={3,42,uint8_t(total),0,0,0};
    CHECK(!access(start,2));
    for(int i=0;i<100;i++){
        CHECK(!access(status,0,false));
        if(status[2]==1)break;
        wait(5);
    }
    CHECK(status[0]==1&&status[1]==42&&status[2]==1&&status[3]==128);
    // DC test vector. Predictor 16000, index zero and all deltas zero.
    uint8_t pkt[170]={2,42,0,0,0,0,0,0x80,0x3e};
    for(unsigned i=0;i<total;i++){
        pkt[2]=i;CHECK(!access(pkt,sizeof pkt));
    }
    CHECK(!access(end,6));CHECK(!access(status,0,false));
    CHECK(status[2]==2&&status[4]==total);
}
void streamClient(void*){
    constexpr unsigned blocks=85,total=blocks*960;
    fromLink=0;
    send(blocks);
    for(int i=0;i<900 && fromLink<total;i++)wait(5);
    wait(35);
    printf("RIG BLE sent %u decoded samples during game, received %u at I2S\n",total,fromLink.load());
    CHECK(fromLink==total && reports>=5);
    uint8_t stop=4;CHECK(!access(&stop,1));
    streamDone=true;vTaskDelete(nullptr);
}
void testLink(port::World &w){
    CHECK(advertising && !radio && !w.hw.connected && w.hw.live==port::Route::Bluetooth);
    advertising=false;radio=true;
    ble_gap_event e{};e.type=BLE_GAP_EVENT_CONNECT;e.connect.conn_handle=1;
    events(&e,nullptr);
    uint8_t start[]={1,42};
    CHECK(access(start,2)==BLE_ATT_ERR_INSUFFICIENT_AUTHEN);
    e={};e.type=BLE_GAP_EVENT_PASSKEY_ACTION;e.passkey.conn_handle=1;e.passkey.params.action=BLE_SM_IOACT_DISP;
    events(&e,nullptr);board::pollBluetooth(w.hw);
    CHECK(strlen(w.hw.passkey)==6 && !w.hw.connected);
    e={};e.type=BLE_GAP_EVENT_ENC_CHANGE;e.enc_change.conn_handle=1;events(&e,nullptr);
    e={};e.type=BLE_GAP_EVENT_SUBSCRIBE;e.subscribe.conn_handle=1;e.subscribe.attr_handle=32;
    e.subscribe.cur_notify=1;events(&e,nullptr);board::pollBluetooth(w.hw);
    CHECK(!w.hw.passkey[0] && w.hw.connected);
    fromLink=0;send(12);
    for(int i=0;i<160 && fromLink<4000;i++)wait(5);
    CHECK(fromLink>=4000);
    uint8_t stop=4;CHECK(!access(&stop,1));
    printf("RIG BLE pairing events, protected GATT callbacks, short stream and stop OK\n");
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
            printf("RIG PASS %u contacts, %u frames, %u samples, free internal %u, free PSRAM %u\n",
                   i,frames,samples.load(),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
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
        case Page: testLink(w);break;
        case Cable: testCable(w);break;
        case USBHome: CHECK(mounted);break;
        case Stopped: CHECK(!mounted && !radio && !advertising && w.hw.live==port::Route::Local);break;
        case Stream:
            CHECK(w.quiet && w.hw.live==port::Route::Bluetooth);
            CHECK(xTaskCreatePinnedToCore(streamClient,"ble-sender",6144,nullptr,3,nullptr,0)==pdPASS);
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
