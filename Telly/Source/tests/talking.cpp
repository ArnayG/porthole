// Film the actual LCD renderer and the mixer's left channel. No recording device.
#include "mixer.hpp"
#include "atlas.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace port;
static Color rgb[framePixels];
static std::vector<uint8_t> load(const char* name,size_t size){
    std::vector<uint8_t> data(size);
    FILE* f=fopen(name,"rb");assert(f&&fread(data.data(),1,size,f)==size);fclose(f);return data;
}
int main(){
    const auto art=load("main/art.bin",atlas::bytes);
    const auto wordsData=load("main/words.bin",words::bytes);
    willow::Mixer mixer(wordsData.data());World w;
    w.hw.codec=w.hw.touch=w.hw.store=true;
    FILE* speaker=fopen("checks/telly.pcm","wb");assert(speaker);
    int16_t audio[willow::frames*2];int open=0,shut=0;
    auto frame=[&](){
        for(int k=0;k<5;++k){
            mixer.mix(audio,8,false);
            for(int i=0;i<willow::frames;++i)assert(fwrite(&audio[2*i],2,1,speaker)==1);
        }
        w.hw.playing=mixer.playing();w.hw.speech=mixer.mouth();
        if(w.hw.speech>25)++open;
        if(w.hw.speech==0)++shut;
        w.advance(w.now+50);
        paint(w,art.data(),rgb);assert(fwrite(rgb,2,framePixels,stdout)==framePixels);
    };
    auto say=[&](int extra=15){
        assert(w.phrase.used);
        mixer.replace({w.phrase,nullptr,0,w.phrase.rings()});w.phrase={};
        while(mixer.playing())frame();
        while(extra-->0)frame();
    };
    for(int k=0;k<6;++k)frame();
    w.act(Action::Willow);say(19);
    w.hw.weather.ready=w.hw.weather.havePlace=true;
    w.hw.weather.temp=-1;w.hw.weather.code=73;w.hw.weather.offsetSeconds=-28800;
    w.hw.weather.sampled=w.hw.epoch=1798217220;
    w.command(Command::Morning);say(20);
    w.command(Command::Study);say(32);
    w.advance(w.deadline);say(13);
    w.act(Action::Tea);say(37);
    w.act(Action::Cancel);w.command(Command::Night);say(29);
    assert(open>60&&shut>12);fclose(speaker);
}
