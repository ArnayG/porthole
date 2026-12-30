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
Controls read(const port::World& w){
    return {1,uint8_t(w.volume),uint8_t(w.brightness),w.flip,w.celsius,w.autoZone,int16_t(w.zone)};
}
}
bool initPreferences(port::World &w){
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
    // Only the selected dial position. Playback, mic and sleep never resume
    // on power-up, and the saved volume is independent of ducking.
    uint8_t preset=0;
    if(nvs_get_u8(prefs,"preset",&preset)==ESP_OK && preset<port::stationCount)
        w.radio.selected=preset;
    targetPreset=savedPreset=w.radio.selected;
    uint8_t wrapped=0;
    w.wrapped=nvs_get_u8(prefs,"wrapped",&wrapped)==ESP_OK && wrapped==1;
    last=stored=read(w);
    return true;
}
bool setWrapped(bool show){
    return prefs && nvs_set_u8(prefs,"wrapped",show?1:0)==ESP_OK && nvs_commit(prefs)==ESP_OK;
}
void updatePreferences(port::World &w){
    if(!prefs)return;
    if(targetStrength!=w.sensitivity){targetStrength=w.sensitivity;saveAt=w.now+1250;}
    if(targetPreset!=w.radio.selected){targetPreset=w.radio.selected;saveAt=w.now+1250;}
    const auto settings=read(w);
    if(std::memcmp(&settings,&last,sizeof(last))!=0){
        last=settings;saveAt=w.now+1250;
    }
    if(!saveAt||w.now<saveAt||w.hw.note==port::Note::Recording)return;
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
