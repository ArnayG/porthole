#pragma once
#include <atomic>
#include <stdint.h>
#include <string.h>

namespace board {

// Porthole Link v1. Mono 16 kHz, 20 ms IMA ADPCM blocks, no file storage.
// One producer (NimBLE host), one consumer (I2S). A completely received
// block is immutable until the consumer releases it. Resets are acknowledged
// by the consumer, so reconnecting cannot race a partial audio block.
class AudioLink {
public:
    static constexpr unsigned frames=320, encoded=163, capacity=128;
    static constexpr unsigned header=7, maxWrite=header+encoded, statusBytes=12;
    static constexpr unsigned tickSamples=240;
    static_assert((capacity&(capacity-1))==0 && capacity<256);
    static_assert(frames*3==tickSamples*4);
private:
    uint8_t queue[capacity][encoded]{};
    uint8_t assembly[encoded]{};
    unsigned received=0;
    std::atomic<unsigned> head{0},tail{0},generation{0},confirmed{0};
    std::atomic<unsigned> next{0},token{0},underruns{0};
    std::atomic<bool> finalBlock{false},running{false};
    int16_t decoded[frames]{};
    unsigned offset=0;
    int previous=0;
    bool warm=false;

    static uint32_t read32(const uint8_t *p){
        return p[0]|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
    }
    unsigned queued()const{
        unsigned r=tail.load(),w=head.load();
        return w-r>capacity?capacity:w-r;
    }
public:
    static void decode(const uint8_t *packet,int16_t *pcm){
        // Predictor is sample 0. The following 319 nibbles are low first.
        static constexpr int step[]={
            7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,
            73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,
            408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,
            1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,
            5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,
            18500,20350,22385,24623,27086,29794,32767};
        static constexpr int adjust[]={-1,-1,-1,-1,2,4,6,8};
        int predictor=int16_t(packet[0]|(packet[1]<<8));
        pcm[0]=predictor;
        int index=packet[2]>88?88:packet[2];
        for(unsigned i=0;i<frames-1;i++){
            int code=(packet[3+i/2]>>((i&1)*4))&15;
            int s=step[index],d=s>>3;
            if(code&4)d+=s;
            if(code&2)d+=s>>1;
            if(code&1)d+=s>>2;
            predictor+=(code&8)?-d:d;
            if(predictor>32767)predictor=32767;
            if(predictor<-32768)predictor=-32768;
            pcm[i+1]=int16_t(predictor);
            index+=adjust[code&7];
            if(index>88)index=88;
            if(index<0)index=0;
        }
    }
    // Host task only. Use zero for Stop or physical disconnect.
    void reset(uint8_t id=0){
        generation.fetch_add(1);
        received=0;next=0;finalBlock=false;underruns=0;token=id;
    }
    bool write(const uint8_t *p,unsigned n){
        if(!p||!n||n>maxWrite)return false;
        if(n==1 && p[0]==4){reset();return true;}
        if(n==2 && p[0]==1 && p[1]){reset(p[1]);return true;}
        if(n<6||!p[1]||p[1]!=token.load()||generation!=confirmed.load()||
           read32(p+2)!=next.load())return false;
        if(n==6&&p[0]==3){finalBlock=true;return true;}
        if(n<=header||p[0]!=2||finalBlock||queued()>=capacity)return false;
        unsigned pos=p[6],count=n-header;
        if(!pos)received=0; // a retry always starts with offset zero
        if(pos!=received||pos+count>encoded)return false;
        memcpy(assembly+pos,p+header,count);
        received+=count;
        if(received==encoded){
            received=0;
            if(assembly[2]>88)return false;
            unsigned h=head.load();
            memcpy(queue[h&(capacity-1)],assembly,encoded);
            head.store(h+1);
            next.fetch_add(1);
        }
        return true;
    }
    // Host task only. Each report is cumulative. There is no per-frame
    // acknowledged ATT round trip, even on a link with a small MTU.
    void status(uint8_t *p)const{
        const unsigned id=token.load(),seq=next.load(),left=queued();
        bool ready=id && confirmed.load()==generation.load();
        p[0]=1;p[1]=uint8_t(id);p[2]=!ready?0:finalBlock?2:1;
        p[3]=ready?uint8_t(capacity-left):0;
        for(int i=0;i<4;i++)p[i+4]=uint8_t(seq>>(8*i));
        p[8]=uint8_t(left);p[9]=running.load();
        unsigned drops=underruns.load();
        p[10]=uint8_t(drops);p[11]=uint8_t(drops>>8);
    }
    unsigned buffered()const{return queued();}
    // I2S task only. One 5ms tick. First fill is 300ms. If the radio falls
    // behind, rebuffer instead of producing repeated gaps at every packet.
    unsigned render(int16_t *out,bool enabled){
        unsigned gen=generation.load();
        if(gen!=confirmed.load()||!enabled){
            tail.store(head.load());
            warm=false;running=false;offset=0;previous=0;
            confirmed.store(gen);
            return 0;
        }
        if(offset==0){
            unsigned n=queued();
            if(!n){
                if(warm&&!finalBlock)underruns.fetch_add(1);
                warm=false;running=false;return 0;
            }
            if(!warm&&n<15&&!finalBlock)return 0;
            decode(queue[tail.load()&(capacity-1)],decoded);
            if(!warm)previous=decoded[0];
            warm=true;running=true;
        }
        for(unsigned j=0;j<tickSamples;j+=3){
            int s=decoded[offset++];
            out[j]=int16_t((2*previous+s)/3);
            out[j+1]=int16_t((previous+2*s)/3);
            out[j+2]=int16_t(s);
            previous=s;
        }
        if(offset==frames){offset=0;tail.fetch_add(1);}
        return tickSamples;
    }
};
static_assert(sizeof(AudioLink)<24*1024,"Bluetooth queue exceeded the PSRAM budget");
}
