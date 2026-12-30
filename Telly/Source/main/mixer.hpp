#pragma once
#include "world.hpp"
#include <cstring>

namespace willow {
// Mono, 16 kHz. A 10 ms slice of local audio never needs the network or an SD card.
constexpr int rate=16000, frames=160;
struct Playback {
    port::Phrase phrase{};
    const int16_t *pcm=nullptr;
    int size=0;
    bool chime=false;
};
class Mixer {
    const uint8_t *bank;
    Playback play{};
    int position=0, word=0, level=0, wet=0, wind=0, treble=0, spray=0;
    int bell=0,drop=0,dropStep=0;
    uint32_t noise=13579, phase=0, dropPhase=0;
    static int pulse(uint32_t p){
        int k=int(p>>22)&511;
        int value=k*(512-k)/4;
        return (p&0x80000000u)?-value:value;
    }
    int weather(){
        // Filtered air, lightly resonant droplets and a slow fade at the edges.
        noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;
        int n=int(noise>>16)-32768;
        wind+=(n-wind)/21;
        treble+=(n-treble)/3;
        spray+=(wind-spray)/74;
        if((noise&2047u)<3){
            drop=1200;dropPhase=0;dropStep=140000000+int((noise>>10)&0x07ffffff);
        }
        int s=(treble+wind*2-spray)/5;
        if(drop){
            dropPhase+=uint32_t(dropStep+drop*128000);
            --drop;
            s+=pulse(dropPhase)*port::min(drop,(1200-drop)*14)/5600;
        }
        return s*wet/8192;
    }
    int foreground(){
        if(bell){
            int t=6400-bell--;
            int length=t%3200;
            phase+=t<3200?236223201u:321048805u;
            return pulse(phase)*port::min(3200-length,length*12)/5100;
        }
        if(position<play.size){
            int sample=play.pcm[position];
            int fade=port::min(128,port::min(play.size-position,position));
            ++position;
            return sample*fade/128;
        }
        while(word<play.phrase.used){
            const int id=int(play.phrase.ids[word]);
            if(id>=int(words::count)){word++;position=0;continue;}
            const auto &where=words::table[id];
            if(unsigned(position)<where.length)return words::decode[bank[where.offset+position++]];
            word++;position=0;
        }
        return 0;
    }
public:
    explicit Mixer(const uint8_t *clips):bank(clips){}
    void replace(const Playback &p){
        play=p;word=position=0;phase=0;bell=p.chime?6400:0;
        if(!play.pcm)play.size=0;
        if(play.size)play.phrase.used=0;
    }
    bool playing()const{return bell || position<play.size || word<play.phrase.used;}
    bool raining()const{return wet>0;}
    void mix(int16_t *out,int volume,bool rain){
        const int target=port::clamp(volume,0,10)*160;
        for(int i=0;i<frames;i++){
            level+=port::clamp(target-level,-5,5);
            wet+=port::clamp((rain?8192:0)-wet,-1,1);
            const int s=foreground()+(wet?weather():0);
            const int16_t sample=int16_t(port::clamp(s*level/1600,-30000,30000));
            out[2*i]=out[2*i+1]=sample;
        }
    }
};

// A stereo I2S frame can have one live slot or two duplicate slots. Pick
// the stronger channel per slice and reject any residual DC on the input.
struct InputFilter {
    int offset=0;
    int convert(const int16_t *stereo,int16_t *mono){
        int energy[2]{};
        for(int i=0;i<frames*2;i++){
            int s=stereo[i];energy[i&1]+=s>=0?s:-s;
        }
        const int chan=energy[1]>energy[0];
        int peak=0;
        for(int i=0;i<frames;i++){
            const int s=stereo[2*i+chan];
            offset+=s-(offset>>7);
            int v=port::clamp(s-(offset>>7),-32767,32767);
            mono[i]=int16_t(v);
            peak=port::max(peak,v>=0?v:-v);
        }
        return peak;
    }
};
}
