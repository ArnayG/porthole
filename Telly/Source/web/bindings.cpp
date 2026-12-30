// Local browser harness. Only the device endpoints are simulated.
// This file is not part of ESP-IDF's main component.
#include "world.hpp"
#include "atlas.hpp"
#include "mixer.hpp"
#include <cstring>

namespace {
using namespace port;
using R=Request;
using P=Page;
using A=Action;
World w;
alignas(4) uint8_t art[atlas::bytes];
uint8_t clips[words::bytes];
Color pixels[framePixels]{};
int16_t audio[willow::frames*2*10]{};
willow::Mixer mixer(clips);
int64_t recordAt=-1,listenUntil=0;
bool sample=false;
int64_t sampleAt=0;
int recentVoice=0;

void city(){
    auto &wx=w.hw.weather;
    std::strcpy(wx.place,"Seattle, US");
    wx.ready=wx.havePlace=true;
    wx.temp=3;wx.code=73;wx.hi=6;wx.lo=-2;wx.offsetSeconds=-28800;
    for(int i=0;i<4;i++){
        wx.hours[i]=11+i*3;
        wx.codes[i]=i?3:73;wx.upcoming[i]=5-2*i;
    }
    sample=true;sampleAt=w.now;
    w.hw.online=true;w.hw.net=Link::Online;
    wx.sampled=w.hw.epoch=1798217220;
    w.manualAt=-1;w.autoZone=true;
    w.dirty=true;
}
void reset(){
    auto time=w.now;
    w=World{};w.now=time;w.pal.begin(Story::Hello,time);
    w.hw.touch=w.hw.codec=w.hw.store=true;
    sample=false;listenUntil=0;recordAt=-1;recentVoice=0;
    mixer=willow::Mixer(clips);
}
void hardware(){
    auto &h=w.hw;
    if(sample)h.epoch=1798217220+(w.now-sampleAt)/1000;
    if(w.page==P::Network && !w.ssid[0]){std::strcpy(w.ssid,"Pine Lodge (demo)");w.knownNetwork=true;}
    if(w.page==P::Keyboard && w.field!=Input::City){
        w.change(P::Network);w.message("Use the demo network");
    }
    if(!w.voice)listenUntil=0;
    if(listenUntil && w.now>=listenUntil){
        listenUntil=0;w.command(Command::Time);
    }
    if(recordAt>=0){
        int t=int(w.now-recordAt);
        h.recorded=16*clamp(t,0,3200);
        h.peak=1000+(t*181)%12000;
        if(t>=3200){recordAt=-1;h.note=Note::Review;}
    }
    switch(w.request){
    case R::CampusJoin:
        std::strcpy(w.ssid,"Stanford");w.remember=w.rememberCampus;w.knownNetwork=true;
        h.savedWifi=w.remember;city();std::strcpy(h.weather.place,"Stanford, CA");
        w.message("Demo only. Use the real TV.");break;
    case R::Join:h.savedWifi=w.remember;w.knownNetwork=true;h.online=true;h.net=Link::Online;w.message("Simulated network");break;
    case R::Place:h.net=Link::Place;std::strcpy(h.weather.candidate,"Seattle, Washington, US");break;
    case R::Accept:city();break;
    case R::Refresh:{
        const bool campus=!std::strcmp(h.weather.place,"Stanford, CA");
        city();if(campus)std::strcpy(h.weather.place,"Stanford, CA");
        break;
    }
    case R::Forget:h.savedWifi=false;h.online=false;h.net=Link::Off;h.weather={};h.epoch=0;sample=false;break;
    case R::VoiceOnce:if(w.voice)listenUntil=w.now+1700;break;
    case R::Record:recordAt=w.now;h.note=Note::Recording;mixer.replace({});break;
    case R::Finish:recordAt=-1;h.note=Note::Review;break;
    case R::Keep:h.hasNote=true;h.note=Note::Idle;mixer.replace({});break;
    case R::Delete:h.hasNote=false;h.note=Note::Idle;mixer.replace({});break;
    case R::Discard:h.note=Note::Idle;mixer.replace({});break;
    case R::Pack:w.voice=false;mixer.replace({});break;
    case R::Unpack:case R::Play:case R::Demo:w.phrase.add(words::welcome);break;
    case R::Stop:mixer.replace({});break;
    default:break;
    }
    w.request=R::None;
    if(w.phrase.used){
        mixer.replace({w.phrase,nullptr,0,w.phrase.ids[0]==words::done});
        w.phrase.used=0;
    }
    const bool speaking=mixer.playing();
    const auto mic=!w.voice?Mic::Off:listenUntil?Mic::Listening:Mic::Waiting;
    if(speaking!=h.playing||mic!=h.mic){h.playing=speaking;h.mic=mic;w.dirty=true;}
    w.advance(w.now);
}
}
#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
EXPORT(story) int story(){return int(w.pal.scene);}
EXPORT(seed) void seed(unsigned dice){w.pal.seed(dice);}
EXPORT(artwork) uint8_t *artwork(){return art;}
EXPORT(voices) uint8_t *voices(){return clips;}
EXPORT(artBytes) int artBytes(){return sizeof art;}
EXPORT(voiceBytes) int voiceBytes(){return sizeof clips;}
EXPORT(controls) int controls(){return (w.flip?1:0)|(w.volume<<1)|((w.page==P::Night?1:w.brightness)<<5)|(int(w.page)<<9);}
EXPORT(tick) Color *tick(int ms,int still){
    w.advance(ms);hardware();
    if(!w.dirty)return nullptr;
    auto t=w.now;
    if(still && w.page==P::Home)w.now=0;
    paint(w,art,pixels);w.now=t;
    return pixels;
}
EXPORT(touch) void touch(int down,int x,int y){
    if(down<0){w.cancelTouch();return;}
    w.touch(down,w.flip?479-x:x,w.flip?319-y:y);
    hardware();
}
EXPORT(samples) int16_t *samples(){
    // Browser queues audio in 100 ms slices. Delay the envelope one
    // block to line up with scheduled playback.
    w.hw.speech=recentVoice;
    int sum=0;
    for(int i=0;i<10;++i){
        mixer.mix(audio+2*willow::frames*i,w.volume,w.rainEnd>w.now);
        sum+=mixer.expression();
    }
    recentVoice=sum/10;
    return audio;
}
EXPORT(scene) void scene(int n){
    reset();
    if(n==1){city();w.command(Command::Morning);}
    if(n==2)w.startTimer(5);
    if(n==3)w.act(A::Games);
    if(n==5)w.act(A::Campus);
    if(n==4)w.command(Command::Rain);
    hardware();
}
