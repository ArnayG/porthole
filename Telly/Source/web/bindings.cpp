// Local browser harness. Only the device endpoints are simulated.
// This file is not part of ESP-IDF's main component.
#include "world.hpp"
#include "region.hpp"
#include "slide.hpp"
#include "phrases.hpp"
#include "atlas.hpp"
#include "mixer.hpp"
#include "air_demo.hpp"
#include <cstring>

namespace {
using namespace port;
using R=Request;
using P=Page;
using A=Action;
World w;
alignas(4) uint8_t art[atlas::bytes];
uint8_t clips[words::bytes];
Color canvas[framePixels]{},buffer[framePixels]{},slidingPixels[framePixels]{};
Color *pixels=canvas,*prior=buffer;
Pages pages;
int16_t audio[willow::frames*2*10]{};
willow::Mixer mixer(clips);
demo::OnAir station(clips);
uint8_t example[11994]{};
bool radioListen=false;
// Simulated nonvolatile memory for this tab only. Neither a scripted
// scene nor a typed command grants permission for voice to resume.
bool savedVoice=false,savedGift=true;
int savedVolume=5,savedLight=8;
bool savedFlip=false;
uint64_t savedFavorites=0;
int savedStation=0;
int64_t recordAt=-1,listenUntil=0;
bool sample=false;
int64_t sampleAt=0;
int8_t shapes[10]{};
char timerInput[160]{};

void city(const char *label=homeCity){
    auto &wx=w.hw.weather;
    std::strcpy(wx.place,label);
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
    pages={};pixels=canvas;prior=buffer;
    w=World{};w.voice=savedVoice;w.giftQueued=savedGift;w.now=time;
    w.volume=savedVolume;w.brightness=savedLight;w.flip=savedFlip;w.pal.begin(Story::Hello,time);
    w.radio.favorites=savedFavorites;w.radio.selected=savedStation;
    w.hw.touch=w.hw.codec=w.hw.store=true;
    sample=false;listenUntil=0;recordAt=-1;w.hw.practiceOnly=true;
    mixer=willow::Mixer(clips);station.reset();radioListen=false;
}
void hardware(){
    auto &h=w.hw;
    if(sample)h.epoch=1798217220+(w.now-sampleAt)/1000;
    if(w.page==P::Network && !w.ssid[0]){std::strcpy(w.ssid,"Pine Lodge (demo)");w.knownNetwork=true;}
    if(w.page==P::Keyboard && w.field!=Input::City){
        w.change(P::Network);w.message("Use the demo network");
    }
    if(w.radio.wanted){
        w.radio.status=Air::Playing;
        w.radio.level=15+int(w.now/97*13%65);
        if(w.radio.selected>=4){
            // Fictional example credits only. No streaming or audio analysis.
            static constexpr Track examples[]={
                {"Moonlit Postcards","Juniper & the Pines"},
                {"Lanterns Along the Midnight Railway","Last Ferry & the Northern Lights"},
                {"Tundra Lights","North Ferry"}
            };
            const int index=int((w.radio.selected+(w.now-sampleAt)/16500)%3);
            if(w.radio.updateTrack(w.radio.tag(),examples[index],w.now))w.dirty=true;
        }
    }
    if(!w.voice||w.page==P::Teach||w.timerEditor||w.dropAnswer||(radioListen&&!w.radio.wanted))listenUntil=0;
    w.dropAnswer=false;
    if(w.page==P::Teach&&w.lesson!=Lesson::None){
        int t=int(w.now-w.lessonSince);
        h.signal=recording(w.lesson)&&t>460?16+(t*3/10)%74:0;
        if(t>(recording(w.lesson)?2100:380))w.finishLesson(w.lesson==Lesson::Check?
            (w.takes==2||h.learned?Answer::Personal:Answer::Default):Answer::Good);
    }
    if(listenUntil && w.now>=listenUntil){
        listenUntil=0;if(!radioListen && !w.radio.wanted && w.page!=P::Timer)w.command(Command::Time);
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
        h.savedWifi=w.remember;city();
        w.message("Demo only. Use the real TV.");break;
    case R::Join:h.savedWifi=w.remember;w.knownNetwork=true;city();w.message("Simulated network");break;
    case R::Place:h.net=Link::Place;std::strcpy(h.weather.candidate,"Seattle, Washington, US");break;
    case R::Accept:city("Seattle, US");break;
    case R::Refresh:{
        city(!std::strcmp(h.weather.place,"Seattle, US")?"Seattle, US":homeCity);
        break;
    }
    case R::Forget:h.savedWifi=false;h.online=false;h.net=Link::Off;h.weather={};h.epoch=0;sample=false;break;
    case R::VoiceOnce:
        radioListen=w.radio.wanted;
        if(w.voice)listenUntil=w.now+(radioListen?4400:w.page==P::Timer?7400:1700);
        break;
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
        mixer.replace({w.phrase,nullptr,0,w.phrase.rings()});
        w.phrase={};
    }
    if(w.giftChanged){
        savedGift=w.giftQueued;w.giftChanged=false;
        if(w.page==P::Settings)w.message(savedGift?"Gift on next startup":"Gift mode off");
    }
    savedVolume=w.volume;savedLight=w.brightness;savedFlip=w.flip;
    if(w.voiceChanged){savedVoice=w.voice;w.voiceChanged=false;}
    if(w.radio.changed){savedFavorites=w.radio.favorites;w.radio.changed=false;}
    savedStation=w.radio.selected;
    const bool speaking=mixer.playing()||h.speech>=0;
    const auto mic=(!w.voice||w.blocked())?Mic::Off:(listenUntil||station.listening())?Mic::Listening:Mic::Waiting;
    if(speaking!=h.playing||mic!=h.mic){h.playing=speaking;h.mic=mic;w.dirty=true;}
    w.advance(w.now);
}
}
#define EXPORT(name) extern "C" __attribute__((export_name(#name)))
EXPORT(timerText) char *timerText(){return timerInput;}
EXPORT(sayTimer) int sayTimer(){
    using namespace willow::timer_words;
    int secs=english(timerInput,sizeof timerInput);
    timerInput[sizeof timerInput-1]=0;
    const auto action=phrases::typed(timerInput);
    std::memset(timerInput,0,sizeof timerInput);
    if(w.radio.wanted&&!duringRadio(action))return -7;
    if(w.blocked()||w.page==Page::Teach||w.timerEditor)return -5;
    if(action!=Command::Invalid&&action!=Command::AskDuration){
        listenUntil=0;w.voice=true;
        w.command(action);hardware();return -6;
    }
    if(w.active())return -4;
    if(secs==unknown||secs==unclear)return unclear;
    listenUntil=0;
    w.voice=true; // This harness never opens the browser microphone.
    w.command(timerCommand(secs));
    hardware();
    return secs;
}
EXPORT(exampleData) uint8_t *exampleData(){return example;}
EXPORT(exampleSize) int exampleSize(){return sizeof example;}
EXPORT(exampleState) int exampleState(){return station.stopped>=0?2:station.listening()?1:0;}
EXPORT(voiceEnabled) int voiceEnabled(){return w.voice;}
EXPORT(simOnline) int simOnline(){return w.hw.online;}
EXPORT(radioPreset) int radioPreset(){return w.radio.selected+1;}
EXPORT(savedStations) int savedStations(){return w.radio.count();}
EXPORT(trackTitle) const char *trackTitle(){return w.radio.track.title;}
EXPORT(trackArtist) const char *trackArtist(){return w.radio.track.artist;}
EXPORT(radioPage) int radioPage(){return w.radio.view==Guide::Song?-2:w.radio.view==Guide::Dial?0:w.radio.view==Guide::Genres?-1:1+w.radio.sheet;}
EXPORT(playingRadio) int playingRadio(){return w.radio.wanted?1+w.radio.selected:0;}
EXPORT(timeLeft) int timeLeft(){return int((w.remaining()+999)/1000);}
EXPORT(story) int story(){return int(w.pal.scene);}
EXPORT(seed) void seed(unsigned dice){w.pal.seed(dice);}
EXPORT(artwork) uint8_t *artwork(){return art;}
EXPORT(voices) uint8_t *voices(){return clips;}
EXPORT(artBytes) int artBytes(){return sizeof art;}
EXPORT(voiceBytes) int voiceBytes(){return sizeof clips;}
EXPORT(controls) int controls(){return (w.flip?1:0)|(w.volume<<1)|((w.bedside()?1:w.brightness)<<5)|(int(w.page)<<9);}
EXPORT(tick) Color *tick(int ms,int still){
    w.advance(ms);hardware();
    if(!w.dirty&&!pages.active())return nullptr;
    auto t=w.now;
    if(still && w.page==P::Home){w.now=0;w.pawTransition.sampled=-1;}
    bool drawn=pages.render(w,art,pixels,prior,!still);w.now=t;
    if(!drawn)return nullptr;
    if(!pages.active())return pixels;
    pages.slide.compose(slidingPixels,prior,pixels);return slidingPixels;
}
EXPORT(touch) void touch(int down,int x,int y){
    if(down<0){w.cancelTouch();return;}
    w.touch(down,w.flip?479-x:x,w.flip?319-y:y);
    hardware();
}
EXPORT(samples) int16_t *samples(){
    // Keep each 10 ms shape aligned with its slice, even if the browser is
    // rendering or buffering further ahead than the physical audio clock.
    for(int i=0;i<10;++i){
        station.mix(w,mixer,audio+2*willow::frames*i,example,sizeof example);
        shapes[i]=int8_t(mixer.mouth());
    }
    return audio;
}
EXPORT(shapes) int8_t* envelopes(){return shapes;}
EXPORT(lips) void lips(int value){w.hw.speech=clamp(value,-1,100);}
EXPORT(scene) void scene(int n){
    reset();
    if(n==10 || (n==0&&w.giftQueued)){w.giftQueued=true;w.welcome();}
    if(n==1){city();w.command(Command::Morning);}
    if(n==2)w.startTimer(5);
    if(n==3)w.act(A::Games);
    if(n==6)w.act(A::Nook);
    if(n==5)w.act(A::Campus);
    if(n==7){city();w.act(A::Radio);}
    if(n==9){city();w.radio.selected=54;w.act(A::Radio);w.act(A::AirPlay);}
    if(n==8){
        city();w.voice=true;w.act(A::AirPlay);station.interrupt();
    }

    if(n==4)w.command(Command::Rain);
    hardware();
}
