// A repeatable walkthrough of the release renderer, page animations and mixer.
// No network or microphone. The radio scene runs the offline keyword
// detector on synthetic speech. Other actions exercise the state machine.
#include "mixer.hpp"
#include "../web/air_demo.hpp"
#include "atlas.hpp"
#include "slide.hpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace port;
using A=Action;
using C=Command;
static Color a[framePixels],b[framePixels],display[framePixels];
static std::vector<uint8_t> load(const char* name,size_t size){
    std::vector<uint8_t> data(size);
    FILE *in=fopen(name,"rb");assert(in&&fread(data.data(),1,size,in)==size);fclose(in);
    return data;
}
int main(){
    auto art=load("main/art.bin",atlas::bytes),voice=load("main/words.bin",words::bytes);
    FILE* wav=std::fopen("checks/winter.pcm","wb");assert(wav);
    willow::Mixer mixer(voice.data());
    World w;
    auto &h=w.hw;
    w.volume=7;
    demo::OnAir station(voice.data());
    auto sample=load("main/interrupt.ima",11994);
    h.touch=h.store=h.codec=h.online=true;
    h.weather.havePlace=h.weather.ready=true;
    h.weather.temp=-1;h.weather.code=73;h.weather.offsetSeconds=-28800;
    h.weather.sampled=h.epoch=1798217220;
    w.voice=true;h.mic=Mic::Waiting;w.pal.seed(8299);
    Pages pages;Color *front=a,*back=b;
    int moving=0,asked=0,count=0,spoken=0;
    int16_t audio[2*willow::frames];
    auto frames=[&](int ticks){
        assert(ticks>=0);
        for(int i=0;i<ticks;i++){
            ++count;
            h.playing=mixer.playing();h.speech=mixer.mouth();
            if(h.speech>14)++spoken;
            h.signal=h.mic==Mic::Listening?25+count*13%59:0;
            h.epoch=1798217220+count/50;
            w.advance(count*20);
            if(w.dropAnswer){h.mic=Mic::Waiting;w.dropAnswer=false;}
            if(w.request==Request::VoiceOnce){++asked;h.mic=Mic::Listening;}
            if(w.request==Request::Stop)mixer.replace({});
            w.request=Request::None;
            if(w.phrase.used){mixer.replace({w.phrase,nullptr,0,w.phrase.rings()});w.phrase={};}
            if(w.radio.wanted){w.radio.status=Air::Playing;w.radio.level=27+count*5%63;}
            if(station.tick>=0)h.mic=station.listening()?Mic::Listening:Mic::Waiting;
            pages.render(w,art.data(),front,back);
            if(pages.active()){pages.slide.compose(display,back,front);++moving;}
            auto *source=pages.active()?display:front;
            assert(std::fwrite(source,2,framePixels,stdout)==framePixels);
            for(int j=0;j<2;++j){
                station.mix(w,mixer,audio,sample.data(),int(sample.size()));
                for(int k=0;k<willow::frames;++k)assert(std::fwrite(&audio[k*2],2,1,wav)==1);
            }
        }
    };
    auto press=[&](A act,int delay){w.act(act);frames(delay);};
    auto cell=[&](int n){w.act(A(int(A::Cell)+n));};
    // Open the middle home tab, tune in and return to the clock.
    frames(50);press(A::Radio,56);
    w.act(A::AirPlay);station.interrupt();frames(35);
    press(A::Back,162);
    assert(station.awake>0&&station.stopped>station.awake&&w.page==Page::Home&&!w.radio.wanted);
    frames(87);station.reset();
    const int intro=count;assert(intro==390);
    frames(25);
    press(A::Timer,43);press(A::EditTimer,58);press(A::Back,32);
    w.command(C::AskDuration);frames(2);
    while(h.mic!=Mic::Listening){assert(count<intro+380);frames(1);}
    frames(58);h.mic=Mic::Waiting;w.command(timerCommand(150));frames(1);
    while(mixer.playing()){assert(count<intro+640);frames(1);}
    frames(45);assert(w.active()&&w.duration==150);
    press(A::Cancel,22);press(A::Back,43);
    w.command(C::Breathe);frames(105);w.command(C::StopBreathing);frames(47);
    press(A::Games,62);
    press(A::Fishing,54);press(A::GameStart,23);
    for(int i=0;i<3;i++){
        if(i)frames(40);
        assert(w.game.fish>=0);cell(w.game.fish);
    }
    frames(18);assert(w.game.score==3);
    press(A::Back,33);press(A::Stack,55);press(A::GameStart,1);
    for(int i=0;i<3;i++){
        while(std::abs(w.game.blockX()-w.game.shelves[i].x)>9){
            assert(w.game.elapsed<6000);frames(1);
        }
        cell(0);frames(11);
    }
    assert(w.game.score==3);frames(20);
    press(A::Back,36);press(A::Trail,54);press(A::GameStart,31);press(A::GameHint,20);
    while(w.game.stage==Stage::Play){
        int direction=w.game.route();assert(direction>=0&&w.game.steps<4);
        cell(direction);frames(31);
    }
    frames(27);press(A::Back,33);press(A::Back,66);
    assert(w.page==Page::Home&&!w.active()&&!w.radio.wanted&&asked==1&&moving>120&&spoken>25);
    fclose(wav);
    std::fprintf(stderr,"PASS %d walkthrough frames, %d frames of motion, %d speaking.\n",count,moving,spoken);
}
