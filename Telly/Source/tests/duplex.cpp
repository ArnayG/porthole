// No microphone. Feed a fixed computer voice through the on-device detector
// at all eight possible offsets relative to its stride, plus a quiet run.
#include "radio_keyword.hpp"
#include "voice_intent.hpp"
#include "phrases.hpp"
#include "mixer.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace port;
using W=telly::air::Word;
using C=Command;
int main(){
    assert(phrases::typed("hey telly stop radio")==C::StopRadio);
    assert(phrases::typed("hi telly stop the radio")==C::StopRadio);
    assert(phrases::typed("radio off")==C::StopRadio);
    assert(phrases::typed("play radio")==C::PlayRadio);
    assert(phrases::typed("next station")==C::NextStation);
    assert(phrases::typed("radio sleep timer")==C::RadioSleep);
    using willow::Intent;
    for(auto entry:phrases::fixed){
        if(entry.id<C::StopRadio||entry.id>C::RadioSleep)continue;
        Intent check;
        check.observe(int(entry.id),"",1);
        assert(check.resolve(true)==entry.id);
    }
    assert(!duringRadio(C::Message)&&!duringRadio(C::Rain)&&!duringRadio(C::Cancel));
    assert(!duringRadio(C::PlayRadio)&&!duringRadio(C::Missed)&&!duringRadio(C::Help));
    auto *f=std::fopen("main/interrupt.ima","rb");assert(f);
    std::vector<uint8_t> bytes(11994);
    assert(std::fread(bytes.data(),1,bytes.size(),f)==bytes.size());
    assert(std::fgetc(f)==EOF);std::fclose(f);
    telly::Extractor mel;
    telly::air::Keywords detector;
    int16_t samples[160]{};
    unsigned random=62227;
    int successes=0;
    for(int test=-1;test<24;++test){
        detector.reset();mel.reset();
        willow::Ima stream;
        int offset=(96+(test&7))*160;
        int wake=-1,stop=-1;
        for(int n=0;n<370;n++){
            for(int i=0;i<160;i++){
                random=random*1664525u+1013904223u;
                int k=n*160+i-offset;
                int value=test<0||k<0||k>=int(bytes.size())*2?0:stream.read(bytes.data(),k);
                int noise=(int(random>>24)-128);
                samples[i]=test<0?(n<85?0:noise):test<8?value/3:test<16?value/8+noise/5:value/2+noise;
            }
            auto word=detector.push(samples,mel,1);
            if(test<0){assert(word==W::None);continue;}
            if(word==W::Name && wake<0)wake=n;
            if((word==W::Stop||word==W::Complete) && wake>=0 && n-wake>=20 && stop<0)stop=n;
        }
        if(test>=0 && wake>=110 && stop>wake && stop<310)++successes;
    }
    std::printf("PASS radio command mapping, exclusions, silence and %d/24 offset and level checks.\n",successes);
    assert(successes==24);
}
