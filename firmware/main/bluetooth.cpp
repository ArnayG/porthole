// Porthole Link. The S3 has LE GATT, no Classic A2DP receiver.
// No IP stack, network provisioning, filesystem or persistent pairing keys.
#include "audio.hpp"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_sm.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include <atomic>
#include <cstdio>
#include <cstring>

namespace board {
namespace {
constexpr char tag[]="link";
constexpr uint16_t none=BLE_HS_CONN_HANDLE_NONE;
constexpr uint32_t noKey=1000000;
// In canonical order the base is 1BCEB403-7213-41F6-9F48-7940B3718E0D.
// NimBLE takes the 128-bit UUID least-significant byte first.
#define PORT_UUID(n) BLE_UUID128_INIT(0x0d,0x8e,0x71,0xb3,0x40,0x79,0x48,0x9f, \
                                     0xf6,0x41,0x13,0x72,n,0xb4,0xce,0x1b)
const ble_uuid128_t service=PORT_UUID(3), input=PORT_UUID(4), status=PORT_UUID(5);
#undef PORT_UUID
ble_gatt_chr_def chars[3]{};
ble_gatt_svc_def services[2]{};
AudioLink *audio=nullptr;
std::atomic<bool> active{false},synced{false},secured{false},subscribed{false};
std::atomic<uint32_t> pass{noKey},opened{0};
std::atomic<uint16_t> peer{none};
uint16_t statusHandle=0;
uint8_t addressType=0;
bool initialized=false,failed=false;
uint32_t lastReport=0,lastAttempt=0,started=0;
unsigned errors=0;
uint32_t now(){return uint32_t(esp_timer_get_time()/1000);}

int attribute(uint16_t conn,uint16_t,ble_gatt_access_ctxt *ctxt,void *){
    if(!active || !secured || (conn!=none && conn!=peer.load()))
        return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;
    if(ctxt->op==BLE_GATT_ACCESS_OP_READ_CHR){
        uint8_t reply[AudioLink::statusBytes];
        audio->status(reply);
        return os_mbuf_append(ctxt->om,reply,sizeof reply)?BLE_ATT_ERR_INSUFFICIENT_RES:0;
    }
    if(ctxt->op!=BLE_GATT_ACCESS_OP_WRITE_CHR)return BLE_ATT_ERR_UNLIKELY;
    uint8_t packet[AudioLink::maxWrite];
    uint16_t n=0;
    if(ble_hs_mbuf_to_flat(ctxt->om,packet,sizeof packet,&n)||n==0)
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    // Sequence gaps are repaired by the app using the next cumulative ACK.
    return audio->write(packet,n)?0:BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
}
void clearSession(){
    secured=false;subscribed=false;pass=noKey;audio->reset();peer=none;
}
int gap(ble_gap_event *ev,void *){
    switch(ev->type){
    case BLE_GAP_EVENT_CONNECT:{
        if(ev->connect.status)break;
        uint16_t h=ev->connect.conn_handle;
        opened=now();peer=h;
        if(!active){ble_gap_terminate(h,BLE_ERR_REM_USER_CONN_TERM);break;}
        // The phone may choose a different interval. One 170-byte packet
        // per 20 ms, with multiple writes allowed per connection event.
        ble_gap_set_data_len(h,251,2120);
        ble_gap_upd_params params{};
        params.itvl_min=12;params.itvl_max=24;params.supervision_timeout=400;
        ble_gap_update_params(h,&params);
        // Reading the protected status characteristic initiates OS pairing.
        break;
    }
    case BLE_GAP_EVENT_PASSKEY_ACTION:{
        ble_sm_io io{};
        io.action=ev->passkey.params.action;
        const uint16_t h=ev->passkey.conn_handle;
        if(!active||h!=peer||io.action!=BLE_SM_IOACT_DISP){
            ble_gap_terminate(h,BLE_ERR_REM_USER_CONN_TERM);break;
        }
        io.passkey=esp_random()%noKey;
        pass=io.passkey;
        if(ble_sm_inject_io(h,&io))ble_gap_terminate(h,BLE_ERR_REM_USER_CONN_TERM);
        break;
    }
    case BLE_GAP_EVENT_ENC_CHANGE:{
        auto h=ev->enc_change.conn_handle;
        ble_gap_conn_desc info{};
        pass=noKey;
        if(active && h==peer && !ev->enc_change.status && !ble_gap_conn_find(h,&info) &&
           info.sec_state.encrypted && info.sec_state.authenticated){
            secured=true;
        }else ble_gap_terminate(h,BLE_ERR_REM_USER_CONN_TERM);
        break;
    }
    case BLE_GAP_EVENT_SUBSCRIBE:
        if(ev->subscribe.attr_handle==statusHandle && ev->subscribe.conn_handle==peer)
            subscribed=ev->subscribe.cur_notify;
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        clearSession();
        break;
    default:break;
    }
    return 0;
}
int advertise(){
    ble_hs_adv_fields fields{};
    fields.flags=BLE_HS_ADV_F_DISC_GEN|BLE_HS_ADV_F_BREDR_UNSUP;
    fields.uuids128=&service;fields.num_uuids128=1;fields.uuids128_is_complete=1;
    int rc=ble_gap_adv_set_fields(&fields);
    if(rc)return rc;
    const char *name=ble_svc_gap_device_name();
    ble_hs_adv_fields rsp{};
    rsp.name=reinterpret_cast<const uint8_t*>(name);
    rsp.name_len=strlen(name);rsp.name_is_complete=1;
    rc=ble_gap_adv_rsp_set_fields(&rsp);
    if(rc)return rc;
    ble_gap_adv_params p{};
    p.conn_mode=BLE_GAP_CONN_MODE_UND;p.disc_mode=BLE_GAP_DISC_MODE_GEN;
    p.itvl_min=160;p.itvl_max=176;
    return ble_gap_adv_start(addressType,nullptr,BLE_HS_FOREVER,&p,gap,nullptr);
}
esp_err_t init(const char *name){
    auto result=nimble_port_init();
    if(result!=ESP_OK)return result;
    ble_hs_cfg.reset_cb=[](int){synced=false;clearSession();};
    ble_hs_cfg.sync_cb=[](){
        synced=!ble_hs_util_ensure_addr(0) && !ble_hs_id_infer_auto(0,&addressType);
    };
    // The TV displays a different code for each OS pairing prompt.
    ble_hs_cfg.sm_io_cap=BLE_HS_IO_DISPLAY_ONLY;
    ble_hs_cfg.sm_bonding=0;ble_hs_cfg.sm_mitm=1;ble_hs_cfg.sm_sc=1;
    ble_hs_cfg.sm_our_key_dist=0;ble_hs_cfg.sm_their_key_dist=0;
    ble_svc_gap_init();ble_svc_gatt_init();
    chars[0].uuid=&input.u;chars[0].access_cb=attribute;
    chars[0].flags=BLE_GATT_CHR_F_WRITE|BLE_GATT_CHR_F_WRITE_NO_RSP|
                   BLE_GATT_CHR_F_WRITE_ENC|BLE_GATT_CHR_F_WRITE_AUTHEN;
    chars[1].uuid=&status.u;chars[1].access_cb=attribute;
    chars[1].flags=BLE_GATT_CHR_F_READ|BLE_GATT_CHR_F_NOTIFY|
                   BLE_GATT_CHR_F_READ_ENC|BLE_GATT_CHR_F_READ_AUTHEN;
    chars[1].val_handle=&statusHandle;
    services[0].type=BLE_GATT_SVC_TYPE_PRIMARY;services[0].uuid=&service.u;
    services[0].characteristics=chars;
    if(ble_gatts_count_cfg(services)||ble_gatts_add_svcs(services)||
       ble_svc_gap_device_name_set(name))return ESP_FAIL;
    nimble_port_freertos_init([](void*){nimble_port_run();nimble_port_freertos_deinit();});
    return ESP_OK;
}
}

esp_err_t startBluetooth(port::Hardware &hw,AudioLink &queue){
    if(failed)return ESP_FAIL;
    uint8_t mac[6]{};
    if(esp_read_mac(mac,ESP_MAC_BT)!=ESP_OK)return ESP_FAIL;
    snprintf(hw.device,sizeof hw.device,"Porthole %02X%02X",mac[4],mac[5]);
    if(!initialized){
        audio=&queue;
        esp_err_t result=init(hw.device);
        if(result!=ESP_OK){failed=true;return result;}
        initialized=true;
        ESP_LOGI(tag,"BLE host active, free internal %u, free PSRAM %u",
            unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
            unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
    }
    started=now();lastAttempt=started-500;errors=0;
    active=true;
    return ESP_OK;
}
void stopBluetooth(){
    active=false;secured=false;pass=noKey;
    if(!synced)return;
    if(ble_gap_adv_active())ble_gap_adv_stop();
    uint16_t h=peer.load();
    if(h!=none)ble_gap_terminate(h,BLE_ERR_REM_USER_CONN_TERM);
}
void pollBluetooth(port::Hardware &hw){
    uint32_t ms=now();
    uint16_t h=peer.load();
    if(active && synced){
        if(h==none&&!ble_gap_adv_active()&&ms-lastAttempt>=500){
            lastAttempt=ms;
            int result=advertise();
            errors=result?errors+1:0;
            if(errors>=8){hw.audioError=true;stopBluetooth();}
        }
        if(h!=none&&!secured&&ms-opened.load()>55000)
            ble_gap_terminate(h,BLE_ERR_REM_USER_CONN_TERM);
        if(secured&&subscribed&&ms-lastReport>=60){
            lastReport=ms;
            ble_gatts_chr_updated(statusHandle);
        }
    }else if(active&&ms-started>8000){
        hw.audioError=true;stopBluetooth();
    }
    unsigned code=pass.load();
    if(code<noKey)snprintf(hw.passkey,sizeof hw.passkey,"%06u",code);
    else hw.passkey[0]=0;
    hw.connected=secured.load();
    hw.buffered=audio->buffered();
}
}
