// Export the exact TV mixer output with no sound devices or user recordings.
#include "mixer.hpp"
#include <vector>
#include <cstdio>
#include <cassert>
using namespace port;
int main(){
    std::vector<uint8_t> bank(words::bytes);
    FILE *f=fopen("main/words.bin","rb");
    assert(f && fread(bank.data(),1,bank.size(),f)==bank.size());fclose(f);
    willow::Mixer mix(bank.data());
    World w{};w.hw.codec=true;
    int16_t pcm[willow::frames*2];
    int openFrames=0,shutFrames=0;
    auto emit=[&](int n,bool rain=false){
        while(n--){
            mix.mix(pcm,8,rain);
            assert(mix.expression()>=0&&mix.expression()<=100);
            if(mix.expression()>40)openFrames++;
            if(mix.expression()==0)shutFrames++;
            if(rain&&!mix.playing())assert(mix.expression()==0);
            for(int j=0;j<willow::frames;j++)
                assert(fwrite(pcm+j*2,2,1,f)==1);
        }
    };
    f=fopen("checks/Biscuit.pcm","wb");assert(f);
    auto say=[&](){
        assert(w.phrase.used>0);
        mix.replace({w.phrase,nullptr,0,w.phrase.rings()});w.phrase={};
        while(mix.playing())emit(1);
        emit(35);
    };
    w.act(Action::VoiceTest);say();assert(openFrames>20&&shutFrames>25);
    w.hw.epoch=1800000000;
    w.hw.weather.ready=w.hw.weather.havePlace=true;
    w.hw.weather.sampled=w.hw.epoch;
    w.manualMinute=8*60+47;w.manualAt=0;
    w.hw.weather.temp=3;w.hw.weather.code=73;
    w.command(Command::Morning);say();
    w.command(timerCommand(180));say();
    w.command(Command::Night);say();
    w=World{};
    w.command(Command::Study);say();w.advance(w.deadline);say();
    w.act(Action::Tea);say();w.advance(w.deadline);say();
    fclose(f);
    f=fopen("checks/joins.pcm","wb");assert(f);
    for(int clock:{0,65,720,18*60+14,23*60+59}){
        w.manualMinute=clock;w.command(Command::Time);say();
    }
    w.celsius=true;
    for(int temp:{-12,1,11,23,37,55}){
        w.hw.weather.temp=temp;w.hw.weather.code=temp<1?71:1;
        w.command(Command::Forecast);say();
    }
    w.now=119000;w.command(Command::Remaining);say();
    w.phrase.add(words::done);say();
    w.phrase.add(words::welcome);say();fclose(f);
    f=fopen("checks/Rain.pcm","wb");assert(f);
    emit(3600,true);emit(100);
    fclose(f);
    f=fopen("checks/decoded.pcm","wb");assert(f);
    for(auto &span:words::table){
        willow::Ima d{};
        for(unsigned i=0;i<2*span.length;++i){
            int16_t sample=d.read(bank.data()+span.offset,i);
            fwrite(&sample,2,1,f);
        }
    }
    fclose(f);
    puts("Rendered Biscuit, number joins and full rain loop from the device mix.");
}
