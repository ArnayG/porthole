#include "radio_keyword.hpp"
using namespace telly;
extern "C" void scores(const int16_t *input,int ticks,int strength,float *out) {
    static Extractor mel;
    air::Keywords words;
    for (int i=0;i<ticks;++i) {
        air::Evidence val{-100,-100};
        auto event=words.push(input+i*160,mel,strength,&val);
        out[i*3]=val.wake;
        out[i*3+1]=val.stop;
        out[i*3+2]=int(event);
    }
}
