// Personal phrase and AGC tests. No audio devices, recordings or network.
#include "wake_pattern.hpp"
#include "test_input.hpp"
#include "mixer.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <vector>
using namespace telly;
static std::vector<uint8_t> file(const char* f){
    std::ifstream in(f,std::ios::binary);assert(in);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(in),{});
}
static Pattern extract(const std::vector<int16_t>& mono,float ratio,int noise,int rate=100){
    Extractor e;Pattern p{},result{};
    std::mt19937 rnd(315);
    auto start=320*24;
    std::vector<int16_t> out(start+mono.size()*110/100+16000);
    for(int i=0;i<int(out.size());i++){
        int k=(i-start)*rate/100;
        const int v=k>=0&&k<int(mono.size())?int(mono[k]*ratio):0;
        out[i]=int16_t(bound(v+(noise?int(rnd()%(2*noise+1))-noise:0),-32767,32767));
    }
    for(int i=0;i+160<=int(out.size());i+=160){
        if(e.push(out.data()+i,p)&&p.duration>result.duration)result=p;
    }
    e.reset();return result;
}
int main(){
    auto raw=file("main/test_input.bin"),wordsIn=file("main/words.bin");
    std::vector<int16_t> mono;
    for(int i=0;i<probes[0].bytes;i++)mono.push_back(words::decode[raw[i]]);
    Profile p{Profile::code,{extract(mono,.56f,8),extract(mono,.86f,12,102)}};
    assert(p.valid()&&distance(p.take[0],p.take[1])<405);
    for(int pace=96;pace<=104;pace++){
        assert(match(p,extract(mono,.23f,25,pace),1));
    }
    assert(!match(p,extract({},1,13),2));
    assert(!match(Profile{},p.take[0],2));
    Pattern bad=p.take[0];bad.duration=65535;
    assert(!match(p,bad,2));
    int detected=0,negative=0;
    for(unsigned i=1;i<words::count;i++){
        auto item=words::table[i];willow::Ima codec{};
        mono.clear();
        for(unsigned j=0;j<item.length*2;j++)mono.push_back(codec.read(wordsIn.data()+item.offset,j));
        auto pat=extract(mono,.43f,15);
        if(match(p,pat,1))detected++;
        negative++;
    }
    std::printf("PASS personal phrase, 9 pace and level variations. %d false matches across %d other Telly clips\n",detected,negative);
    assert(detected<=1);
    Gain g;
    int16_t samples[160];int largest=0;
    for(int frame=0;frame<180;frame++){
        for(int i=0;i<160;i++)samples[i]=i%2?600:-600;
        g.apply(samples,160,1);largest=samples[1];
    }
    assert(largest>2200&&largest<=2700);
    samples[0]=-32768;samples[1]=32767;g.apply(samples,160,2);
    assert(samples[0]<-31000&&samples[1]>31000);
    std::puts("PASS quiet speech boost, abrupt loud signal, no wraparound");
    willow::Mixer mix(wordsIn.data());int16_t out[320];
    port::Phrase phrase;phrase.add(words::done);mix.replace({phrase,nullptr,0,true});
    for(int i=0;i<39;i++){mix.mix(out,8,false);assert(mix.mouth()==-1);}
    mix.replace({{},samples,160});mix.mix(out,8,false);assert(mix.mouth()==-1);
    for(int i=0;i<20;i++){mix.mix(out,8,true);assert(mix.mouth()==-1);}
    mix=willow::Mixer(wordsIn.data());phrase={};phrase.add(words::ready);mix.replace({phrase});
    int open=0,closed=0;
    while(mix.playing()){
        mix.mix(out,0,false);assert(out[0]==0);
        if(mix.mouth()>40)open++;if(mix.mouth()==0)closed++;
    }
    assert(open>35&&closed>20);
    std::puts("PASS silent and open mouth frames. Speech animation excludes chimes, rain and personal audio");
}
