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
// Standard IMA ADPCM, high nibble first. Each phrase starts with its
// own predictor and index, so a cancelled phrase cannot color the next.
struct Ima {
    int predictor=0,index=0;
    int read(const uint8_t *bank,unsigned cursor){
        static constexpr int change[8]={-1,-1,-1,-1,2,4,6,8};
        static constexpr int step[89]={
            7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,
            50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,
            253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,
            1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,
            3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,
            10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,
            27086,29794,32767};
        int byte=bank[cursor/2];
        int part=(cursor&1)?(byte&15):(byte>>4);
        const auto s=step[index];
        int d=s>>3;
        if(part&1)d+=s>>2;
        if(part&2)d+=s>>1;
        if(part&4)d+=s;
        predictor=port::clamp(predictor+(part&8?-d:d),-32768,32767);
        index=port::clamp(index+change[part&7],0,88);
        return predictor;
    }
};
class Mixer {
    const uint8_t *bank;
    Playback play{};
    int position=0, word=0, level=0, wet=0, gap=0, bell=0;
    unsigned rainPosition=0;
    int jaw=0,radioGain=0;
    Ima speech{},shower{words::rainSeed,words::rainIndex};
    uint32_t phase=0;
    static int pulse(uint32_t p){
        int k=int(p>>22)&511;
        int value=k*(512-k)/4;
        return (p&0x80000000u)?-value:value;
    }
    int weather(){
        if(rainPosition==words::ambient.length*2){
            shower={words::rainSeed,words::rainIndex};
            rainPosition=0;
        }
        auto s=shower.read(bank+words::ambient.offset,rainPosition++);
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
        if(gap>0){--gap;return 0;}
        while(word<play.phrase.used){
            const int id=int(play.phrase.ids[word]);
            if(id>=int(words::count)){word++;position=0;continue;}
            const auto &where=words::table[id];
            // For the Christmas opening play just the first sentence
            // of Biscuit's existing welcome. Cut in its natural pause.
            const unsigned end=play.phrase.holiday&&id==words::welcome?16800u:2*where.length;
            if(unsigned(position)<end&&unsigned(position)<2*where.length)
                return speech.read(bank+where.offset,unsigned(position++));
            word++;position=0;speech={};
            // A clock prefix joins directly to the minute and AM/PM.
            // Use a short, natural pause only between complete sentences.
            if(word<play.phrase.used && !(id>=words::clock1 && id<=words::clock12) && id!=words::minus){
                gap=2240;return 0;
            }
        }
        return 0;
    }
public:
    explicit Mixer(const uint8_t *clips):bank(clips){}
    void replace(const Playback &p){
        play=p;jaw=0;word=position=gap=0;phase=0;speech={};bell=p.chime?6400:0;
        if(!play.pcm)play.size=0;
        if(play.size)play.phrase.used=0;
    }
    bool playing()const{return bell || position<play.size || word<play.phrase.used;}
    bool raining()const{return wet>0;}
    int expression()const{return jaw;}
    // Never infer a mouth shape from ambient rain, chimes or recorded audio.
    int mouth()const{return word<play.phrase.used && !bell && !play.size ? jaw : -1;}
    void mix(int16_t *out,int volume,bool rain,const int16_t *radio=nullptr,bool listening=false,int fade=256){
        int energy=0;
        // Radio has its own envelope. Pull it down in about 25 ms on
        // wake, then bring it back over 350 ms after an unanswered call.
        // Neither operation changes the user-selected volume.
        const int aim=radio?(playing()||listening?16:192)*port::clamp(fade,0,256)/8:0;
        const int target=port::clamp(volume,0,10)*160;
        for(int i=0;i<frames;i++){
            level+=port::clamp(target-level,-5,5);
            wet+=port::clamp((rain?(listening?820:8192):0)-wet,-6,1);
            const int dry=foreground();
            energy+=dry<0?-dry:dry;
            // Attenuate live audio under Telly. The analyser only sees his own speech.
            radioGain+=port::clamp(aim-radioGain,-14,1);
            const int air=radio?int(radio[i])*radioGain/8192:0;
            const int s=dry+(wet?weather():0)+air;
            const int16_t sample=int16_t(port::clamp(s*level/1600,-30000,30000));
            out[2*i]=out[2*i+1]=sample;
        }
        // Drive Willow from the active phrase before volume and ambient rain.
        // A fast attack and a slower release keep consonants visible at LCD rates.
        const int open=play.size||bell?0:port::clamp((energy/frames-145)/48,0,100);
        jaw=port::max(open,jaw-18);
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
