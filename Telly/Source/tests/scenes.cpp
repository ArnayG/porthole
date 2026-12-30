// Stream the same RGB565 frames that the board sends to the LCD.
// Each argument specifies story index, start time and frame count at 20 Hz.
#include "world.hpp"
#include "atlas.hpp"
#include <vector>
#include <cstdio>
#include <cassert>
#include <cstdlib>
#include <cstring>
using namespace port;
static Color frame[framePixels];
static std::vector<uint8_t> bank(atlas::bytes);
int main(int argc,char**argv){
    FILE* f=std::fopen("main/art.bin","rb");assert(f);
    assert(std::fread(bank.data(),1,bank.size(),f)==bank.size());std::fclose(f);
    World w;
    w.hw.touch=w.hw.codec=w.hw.store=true;
    w.hw.weather.ready=w.hw.weather.havePlace=true;
    w.hw.weather.temp=-1;w.hw.weather.code=73;w.hw.weather.offsetSeconds=-28800;
    w.hw.weather.sampled=w.hw.epoch=1798217220+11*3600;
    int start=0;
    const char *opt=std::getenv("CUB_CLOCK");
    if(opt && !std::strcmp(opt,"day"))w.hw.weather.sampled=w.hw.epoch=1798217220;
    if(opt && !std::strcmp(opt,"off")){w.hw.weather={};w.hw.epoch=0;}
    for(int arg=1;arg<argc;arg++){
        int id=0,t=0,n=1;
        assert(std::sscanf(argv[arg],"%d,%d,%d",&id,&t,&n)>=2);
        w.page=Page::Home;w.hw.mic=Mic::Off;w.hw.playing=false;
        if(id==90)w.page=Page::Night;
        if(id>=100&&id<=104){
            w.page=Page::Nook;w.pageAt=start-t;w.sipAt=id==103?start-t:-8000;
            w.deadline=id==101?start+1372000:id==102?start+285000:0;
            w.duration=id==101?1500:300;
            w.session=id==101?Session::Study:Session::Tea;
            w.chapters=id==104?3:0;
        }
        if(id==105){w.page=Page::Breathe;w.breathAt=start-t;}
        if(id==106){w.page=Page::Voice;w.voice=true;w.hw.mic=Mic::Waiting;w.hw.signal=48;}
        if(id==107){w.page=Page::Teach;w.voice=true;w.hw.mic=Mic::Waiting;w.takes=0;}
        if(id==108){w.page=Page::Teach;w.lesson=Lesson::First;w.lessonSince=start-t;w.hw.signal=81;}
        if(id==109){w.page=Page::Settings;w.hw.playing=true;w.hw.speech=84;}
        if(id==91)w.page=Page::Finished;
        if(id==92)w.hw.mic=Mic::Listening;
        if(id==93){w.hw.playing=true;w.hw.speech=72;}
        if(id>=90)id=0;
        w.pal.begin(Story(id),start-t);
        for(int k=0;k<n;k++){
            w.now=start+k*50;w.hw.epoch=w.hw.weather.sampled+w.now/1000;
            paint(w,bank.data(),frame);
            if(std::fwrite(frame,2,framePixels,stdout)!=framePixels)return 1;
        }
        start+=n*50;
    }
}
