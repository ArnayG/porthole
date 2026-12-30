#include "preferences.hpp"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include <cstdint>
#include <cstring>

namespace board {
namespace {
nvs_handle_t prefs=0;
struct Controls {
    uint8_t version,volume,light,rotate,metric,automatic;
    int16_t zone;
};
static_assert(sizeof(Controls)==8);
Controls stored{},last{};
int64_t saveAt=0;
int savedStrength=1,targetStrength=1;
int savedPreset=0,targetPreset=0;
constexpr char favoriteKey[]="radio_stars";
uint64_t savedStars=0;
bool starsReady=false;
bool saveStars(uint64_t value){
    if(!prefs||!starsReady)return false;
    if(savedStars==value)return true;
    uint64_t check=0;
    if(nvs_set_u64(prefs,favoriteKey,value)!=ESP_OK)return false;
    if(nvs_commit(prefs)==ESP_OK && nvs_get_u64(prefs,favoriteKey,&check)==ESP_OK && check==value){
        savedStars=value;return true;
    }
    // An uncertain commit must not leak into a later control/voice commit.
    if(nvs_set_u64(prefs,favoriteKey,savedStars)!=ESP_OK || nvs_commit(prefs)!=ESP_OK)
        starsReady=false;
    return false;
}
// This one-byte opt-in is independent of the old controls blob and wake
// profile. Older firmware never recorded consent to resume listening.
constexpr char tourKey[]="gift_boot";
constexpr char voiceKey[]="voice_auto";
constexpr uint8_t voiceOn=0xa5;
bool saveVoice(bool enabled){
    if(!prefs)return false;
    const auto rc=enabled?nvs_set_u8(prefs,voiceKey,voiceOn):nvs_erase_key(prefs,voiceKey);
    if(rc!=ESP_OK && (enabled || rc!=ESP_ERR_NVS_NOT_FOUND))return false;
    if(nvs_commit(prefs)!=ESP_OK)return false;
    uint8_t check=0;
    const auto readback=nvs_get_u8(prefs,voiceKey,&check);
    return enabled?(readback==ESP_OK && check==voiceOn):readback==ESP_ERR_NVS_NOT_FOUND;
}
Controls read(const port::World& w){
    return {1,uint8_t(w.volume),uint8_t(w.brightness),w.flip,w.celsius,w.autoZone,int16_t(w.zone)};
}
}
bool initPreferences(port::World &w){
    w.voice=false;w.voiceChanged=false;
    prefs=0;saveAt=0;starsReady=false;savedStars=0;w.radio={};
    // Never erase an existing partition on an initialization error.
    auto status=nvs_flash_init();
    if(status==ESP_OK)status=nvs_open("willow",NVS_READWRITE,&prefs);
    if(status!=ESP_OK){
        ESP_LOGE("settings","Nonvolatile settings unavailable (%s)",esp_err_to_name(status));
        return false;
    }
    Controls c{};size_t n=sizeof(c);
    if(nvs_get_blob(prefs,"controls",&c,&n)==ESP_OK && n==sizeof(c) && c.version==1 &&
       c.volume<=10 && c.light>=1 && c.light<=10 && c.zone>=-720 && c.zone<=840){
        w.volume=c.volume;w.brightness=c.light;w.flip=c.rotate;w.autoZone=c.automatic;
        w.celsius=c.metric;w.zone=c.zone;
    }
    uint8_t strength=1;
    if(nvs_get_u8(prefs,"wake_level",&strength)==ESP_OK && strength<3)w.sensitivity=strength;
    targetStrength=savedStrength=w.sensitivity;
    // The station ID and favorites are independent of voice and volume.
    // Neither playback nor the sleep timer starts after power-up.
    uint64_t stars=0;
    auto starStatus=nvs_get_u64(prefs,favoriteKey,&stars);
    starsReady=starStatus==ESP_OK||starStatus==ESP_ERR_NVS_NOT_FOUND;
    if(starStatus==ESP_OK)savedStars=w.radio.favorites=stars&port::favoriteMask;
    uint8_t preset=0;
    if(nvs_get_u8(prefs,"preset",&preset)==ESP_OK && preset<port::stationCount)
        w.radio.selected=preset;
    targetPreset=savedPreset=w.radio.selected;
    uint8_t wrapped=0;
    const auto wrapStatus=nvs_get_u8(prefs,"wrapped",&wrapped);
    w.wrapped=wrapStatus==ESP_OK && wrapped==1;
    const bool unwrapped=wrapStatus==ESP_ERR_NVS_NOT_FOUND || (wrapStatus==ESP_OK && wrapped==0);
    uint8_t optIn=0;
    if(nvs_get_u8(prefs,voiceKey,&optIn)==ESP_OK && optIn==voiceOn){
        w.voice=unwrapped;
        // A power cut between wrapping and revoking voice must leave
        // the recipient with a quiet TV, including after unwrapping.
        if(w.wrapped)w.chooseVoice(false);
    }
    uint8_t tour=0;
    const auto welcome=nvs_get_u8(prefs,tourKey,&tour);
    w.giftQueued=welcome==ESP_ERR_NVS_NOT_FOUND||(welcome==ESP_OK&&tour==1);
    w.giftChanged=false;
    last=stored=read(w);
    return true;
}
bool setWrapped(bool show){
    return prefs && nvs_set_u8(prefs,"wrapped",show?1:0)==ESP_OK && nvs_commit(prefs)==ESP_OK;
}
void updatePreferences(port::World &w){
    // A giver may cut power as soon as "Gift on" appears. Finish pending
    // control and dial changes in this frame, before that feedback is drawn.
    const bool flush=w.giftChanged;
    if(flush){
        w.giftChanged=false;
        const uint8_t value=w.giftQueued?1:0;
        uint8_t verify=2;
        const bool ok=prefs && nvs_set_u8(prefs,tourKey,value)==ESP_OK &&
            nvs_commit(prefs)==ESP_OK && nvs_get_u8(prefs,tourKey,&verify)==ESP_OK && verify==value;
        if(!ok){
            w.giftQueued=!w.giftQueued;
            if(prefs&&nvs_set_u8(prefs,tourKey,w.giftQueued?1:0)==ESP_OK)nvs_commit(prefs);
            w.message("Gift setting not saved");
        }else if(w.page==port::Page::Settings){
            w.message(w.giftQueued?"Gift on next startup":"Gift mode off");
        }
    }
    if(w.voiceChanged){
        // Save before drawing feedback. Never wait for the slider delay,
        // write while idle, or infer permission from transient RX activity.
        w.voiceChanged=false;
        w.hw.voiceSaveFailed=!saveVoice(w.voice);
        if(w.hw.voiceSaveFailed){
            // An uncertain enable should not turn into an unexpected restart.
            if(w.voice)saveVoice(false);
            else if(saveVoice(false))w.hw.voiceSaveFailed=false;
            if(w.hw.voiceSaveFailed)w.message(w.voice?"Voice setting not saved":"Mute not saved. Retry.");
        }
    }
    if(w.radio.changed){
        // Only deliberate star taps write the 8-byte mask, before painting
        // success. Scrolling the directory never writes to flash.
        w.radio.changed=false;
        if(!saveStars(w.radio.favorites)){
            w.radio.favorites=savedStars;w.radio.normalize();
            w.radio.starAt=-1000;w.message("Favorites could not be saved");
        }
    }
    if(!prefs)return;
    if(targetStrength!=w.sensitivity){targetStrength=w.sensitivity;saveAt=w.now+1250;}
    if(targetPreset!=w.radio.selected){targetPreset=w.radio.selected;saveAt=w.now+1250;}
    const auto settings=read(w);
    if(std::memcmp(&settings,&last,sizeof(last))!=0){
        last=settings;saveAt=w.now+1250;
    }
    if(!saveAt||(!flush&&w.now<saveAt)||w.hw.note==port::Note::Recording)return;
    saveAt=0;
    if(savedPreset!=targetPreset){
        if(nvs_set_u8(prefs,"preset",uint8_t(targetPreset))==ESP_OK && nvs_commit(prefs)==ESP_OK)
            savedPreset=targetPreset;
        else w.message("Could not save preset");
    }
    if(savedStrength!=targetStrength){
        if(nvs_set_u8(prefs,"wake_level",uint8_t(targetStrength))==ESP_OK && nvs_commit(prefs)==ESP_OK)savedStrength=targetStrength;
        else w.message("Could not save sensitivity");
    }
    if(std::memcmp(&settings,&stored,sizeof(last))==0)return;
    if(nvs_set_blob(prefs,"controls",&settings,sizeof(settings))==ESP_OK&&nvs_commit(prefs)==ESP_OK)stored=settings;
    else w.message("Could not save settings");
}
}
