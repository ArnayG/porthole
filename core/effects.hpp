#pragma once
#include "world.hpp"

namespace port {
// Non-musical interface sounds. One 48 kHz mono voice, generated on demand.
// Nothing is sampled from a movie, player, or the board's microphone.
class Effect {
    Cue cue=Cue::None;
    int pos=0, length=0, low=0;
    uint32_t phase=0, noise=154034u;
public:
    int trigger(Cue what) {
        cue=what; pos=low=0; phase=0;
        switch(what){
        case Cue::None: length=0; break;
        case Cue::Test: length=17760; break;
        case Cue::Knock: length=13920; break;
        case Cue::Win:case Cue::Whirr: length=12000; break;
        case Cue::Bump:case Cue::Launch: length=8600;break;
        case Cue::Click:length=1820;break;
        default: length=5760; break;
        }
        return length;
    }
    bool idle()const{return pos>=length;}
    int16_t next() {
        if(idle())return 0;
        const int i=pos++, left=length-i;
        int f=500, sample=i, len=length, grit=1;
        switch(cue) {
        case Cue::Click: f=940+left/3;grit=4;break;
        case Cue::Knock: sample=i%6960;len=6960;f=sample<450?626:386;grit=2;break;
        case Cue::Whirr: f=135+wave(i,1700)/7+left/100;grit=5;break;
        case Cue::Test:f=355+i/12;grit=0;break;
        case Cue::Bump:f=104+left/36;grit=5;break;
        case Cue::Win:f=430+i/6;break;
        case Cue::Launch:f=235+i/11;grit=4;break;
        case Cue::Pick:f=685+i/4;break;
        default:f=355+(int(cue)-int(Cue::Pulse0))*240+left/28;grit=0;break;
        }
        phase+=uint32_t(f)*89478u;
        int n=int(phase>>22);
        int tone=n<512?n*(512-n)/4:-(n-512)*(1024-n)/4;
        noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;
        low+=(int(noise>>16)-32768-low)/4;
        int amp=min(256,sample*3)*((len-sample)*256/len)/256;
        return int16_t(((tone*(10-grit)+low*grit)/10)*amp/320);
    }
};
}
