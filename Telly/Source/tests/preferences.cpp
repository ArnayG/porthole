// Run the production settings code, with a disposable store. QEMU separately
// checks real IDF reads and writes across resets, including hardware mute.
#include "nvs.h"
#include "preferences.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
using namespace port;
namespace {
using Store=std::map<std::string,uint64_t>;
Store pending,flash;
bool unreadableStars=false;
bool broken=false, unreadable=false, readback=false;
int failCommit=0,failSet=0,failErase=0,writes=0;
int attempt(int &fail){if(!fail)return ESP_OK;--fail;return -1;}
}
int nvs_flash_init(){return broken?-1:ESP_OK;}
int nvs_open(const char* name,int,nvs_handle_t *h){
    assert(!std::strcmp(name,"willow"));*h=4;pending=flash;return ESP_OK;
}
int nvs_get_u8(nvs_handle_t,const char *name,uint8_t *out){
    if((!std::strcmp(name,"voice_auto")&&unreadable)||readback){readback=false;return -1;}
    auto entry=pending.find(name);
    if(entry==pending.end())return ESP_ERR_NVS_NOT_FOUND;
    *out=entry->second;return ESP_OK;
}
int nvs_get_blob(nvs_handle_t,const char* name,void* out,size_t *len){
    assert(*len==sizeof(uint64_t));
    if(!pending.count(name))return ESP_ERR_NVS_NOT_FOUND;
    std::memcpy(out,&pending.at(name),*len);return ESP_OK;
}
int nvs_set_blob(nvs_handle_t h,const char* name,const void* value,size_t len){
    uint64_t bytes=0;assert(sizeof(bytes)==len);
    std::memcpy(&bytes,value,len);return nvs_set_u64(h,name,bytes);
}
int nvs_get_u64(nvs_handle_t,const char *name,uint64_t *out){
    if(unreadableStars||readback){readback=false;return -1;}
    auto entry=pending.find(name);
    if(entry==pending.end())return ESP_ERR_NVS_NOT_FOUND;
    *out=entry->second;return ESP_OK;
}
int nvs_set_u64(nvs_handle_t,const char* name,uint64_t value){
    if(attempt(failSet))return -1;
    ++writes;pending[name]=value;return ESP_OK;
}
int nvs_set_u8(nvs_handle_t,const char* name,uint8_t value){
    if(attempt(failSet))return -1;
    ++writes;pending[name]=value;return ESP_OK;
}
int nvs_erase_key(nvs_handle_t,const char *name){
    if(attempt(failErase))return -1;
    ++writes;return pending.erase(name)?ESP_OK:ESP_ERR_NVS_NOT_FOUND;
}
int nvs_commit(nvs_handle_t){
    if(attempt(failCommit))return -1;
    flash=pending;return ESP_OK;
}
static World boot(){
    World w;w.hw.touch=w.hw.codec=true;
    bool loaded=board::initPreferences(w);
    assert(loaded==!broken);
    return w;
}
static void update(World &w){
    board::updatePreferences(w);assert(!w.voiceChanged);
}
int main(){
    broken=true;
    World w=boot();assert(!w.voice);
    w.act(Action::Enable);update(w);
    assert(w.hw.voiceSaveFailed&&flash.empty());
    broken=false;
    flash={{"wake_level",2},{"preset",1}};
    w=boot();
    assert(!w.voice && w.sensitivity==2 && w.radio.selected==1);
    for(int val=0;val<=255;++val){
        flash["voice_auto"]=uint8_t(val);w=boot();
        assert(w.voice==(val==0xa5));update(w);
    }
    assert(writes==0);
    flash["voice_auto"]=0xa5;unreadable=true;
    assert(!boot().voice);unreadable=false;
    flash["wrapped"]=7;assert(!boot().voice);
    flash["wrapped"]=1;w=boot();assert(!w.voice);
    update(w);assert(!flash.count("voice_auto"));flash["wrapped"]=0;
    w=boot();assert(!w.voice);
    w.act(Action::Enable);update(w);
    assert(w.voice && !w.hw.voiceSaveFailed && flash.at("voice_auto")==0xa5);
    w=boot();assert(w.voice);
    int first=writes;
    for(int i=0;i<10000;i++){
        w.now+=17;w.hw.playing=(i%2)!=0;
        w.hw.mic=i%3==0?Mic::Listening:Mic::Waiting;update(w);
    }
    assert(first==writes);
    w.command(Command::MuteMic);update(w);w=boot();assert(!w.voice);
    w.act(Action::Enable);update(w);assert(boot().voice);
    w.act(Action::Disable);failErase=1;update(w);
    assert(!w.voice&&!w.hw.voiceSaveFailed&&!boot().voice);
    for(int fail=0;fail<3;fail++){
        w=boot();assert(!w.voice);w.act(Action::Enable);
        if(fail==0)failSet=1;
        if(fail==1)failCommit=1;
        if(fail==2)readback=true;
        update(w);assert(w.hw.voiceSaveFailed && !boot().voice);
    }
    w=boot();w.act(Action::Enable);update(w);
    w.act(Action::Disable);failErase=2;update(w);
    assert(!w.voice && w.hw.voiceSaveFailed && std::strstr(w.banner,"not saved"));
    w.chooseVoice(false);update(w);assert(!boot().voice);
    assert(flash.at("wake_level")==2&&flash.at("preset")==1);
    w=boot();w.hw.codec=false;w.act(Action::Enable);update(w);assert(!w.voice&&!boot().voice);
    w=boot();w.act(Action::Enable);update(w);
    assert(w.radio.favorites==0&&w.radio.selected==1);
    first=writes;
    w.act(Action::Radio);w.act(Action::AllStations);
    for(int i=0;i<250;i++){w.act(Action::NextStation);w.now+=1800;update(w);}
    assert(first==writes);
    w.act(Action::Back);
    for(int i=0;i<stationCount;i++){
        w.radio.tune(i,false,w.now,1);w.act(Action::Star);update(w);
        assert(w.radio.saved(i));
    }
    assert(writes==first+stationCount);
    w.now+=1400;update(w);
    w=boot();assert(w.voice&&w.radio.favorites==favoriteMask&&w.radio.selected==stationCount-1);
    assert(!w.radio.wanted&&!w.radio.sleepAt);
    first=writes;
    for(int i=0;i<10000;i++){w.now+=20;update(w);}
    assert(first==writes);
    for(int fail=0;fail<3;fail++){
        w=boot();w.act(Action::Radio);w.act(Action::Star);
        if(!fail)failSet=1;
        if(fail==1)failCommit=1;
        if(fail==2)readback=true;
        update(w);assert(!w.radio.changed&&w.radio.favorites==favoriteMask);
        assert(std::strstr(w.banner,"not be saved"));
        assert(boot().radio.favorites==favoriteMask);
    }
    unreadableStars=true;
    w=boot();assert(w.radio.favorites==0);w.act(Action::Radio);w.act(Action::Star);update(w);
    unreadableStars=false;w=boot();assert(w.radio.favorites==favoriteMask);
    w.act(Action::Radio);w.act(Action::Star);update(w);
    w=boot();assert(!w.radio.saved(stationCount-1)&&w.radio.count()==stationCount-1);
    flash["radio_stars"]=UINT64_MAX;flash["preset"]=254;
    w=boot();assert(w.voice&&w.radio.favorites==favoriteMask&&!w.radio.selected);
    assert(flash.at("wake_level")==2);
    flash.clear();first=writes;
    w=boot();assert(w.giftQueued&&!w.voice&&!w.wrapped&&!w.flip&&w.volume==5&&w.brightness==8);
    assert(w.zone==-480&&w.autoZone&&!w.celsius&&!w.radio.favorites&&!w.radio.selected);
    w.welcome();w.advance(7400);assert(w.tour==1);update(w);
    assert(writes==first && boot().giftQueued);
    w=boot();w.welcome(2);w.act(Action::Skip);update(w);
    assert(w.page==Page::Home && !boot().giftQueued);
    w=boot();w.act(Action::Settings);
    w.brightness=3;w.volume=7;w.autoZone=false;w.zone=120;w.celsius=true;
    w.sensitivity=2;w.radio.selected=29;w.radio.favorites=1ULL<<29;w.radio.changed=true;
    w.chooseVoice(true);w.act(Action::GiftMode);update(w);
    const auto preserved=flash;
    w=boot();assert(w.giftQueued&&w.brightness==3&&w.volume==7&&!w.autoZone&&w.zone==120&&w.celsius);
    assert(w.voice&&w.sensitivity==2&&w.radio.selected==29&&w.radio.saved(29));
    w.welcome();w.advance(2020);assert(w.blocked());
    w.advance(6500);assert(w.tour==1);w.act(Action::TourNext);update(w);
    assert(boot().giftQueued); // unplug during the tutorial
    w=boot();w.welcome(4);w.act(Action::Skip);update(w);
    auto expected=preserved;expected["gift_boot"]=0;
    assert(flash==expected&&!boot().giftQueued);
    for(int fail=0;fail<3;fail++){
        w=boot();w.act(Action::Settings);w.act(Action::GiftMode);
        if(fail==0)failSet=1;
        if(fail==1)failCommit=1;
        if(fail==2)readback=true;
        update(w);assert(!w.giftQueued&&!boot().giftQueued&&flash==expected);
    }
    w=boot();w.act(Action::Settings);
    w.act(Action::GiftMode);update(w);assert(flash==preserved);
    w.act(Action::GiftMode);update(w);assert(flash==expected);
    std::puts("PASS first boot, interruption, skip, replay, cancel, control flush, readback failures and unchanged preferences.");
    std::puts("PASS star every station, high bits, reboot, removal, failed writes and zero idle or directory writes.");
    std::puts("PASS stored voice opt-in, 256 byte values, legacy preferences, bad reads, interrupted wrap, save failures, mute retry and 10000 idle updates without writes.");
}
