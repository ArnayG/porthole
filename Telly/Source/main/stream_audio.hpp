#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include "vendor/minimp3.h"

namespace broadcast {
// One producer (the TLS/decoder task) and one consumer (the codec task).
// A tag per 10 ms packet prevents old audio leaking across retunes.
constexpr int sampleRate=16000, quantum=160;
struct Packet { unsigned tag; int16_t pcm[quantum]; };
struct Pipe {
    static constexpr unsigned slots=256, prefill=85;
    Packet data[slots];
    std::atomic<unsigned> in{0},out{0};
    bool primed=false;
    unsigned consumerTag=0;
    bool offer(const Packet &b){
        const unsigned i=in.load(std::memory_order_relaxed);
        if(i-out.load(std::memory_order_acquire)>=slots)return false;
        data[i%slots]=b;
        in.store(i+1,std::memory_order_release);return true;
    }
    bool pull(unsigned tag,int16_t *dest){
        if(tag!=consumerTag){consumerTag=tag;primed=false;}
        unsigned start=out.load(std::memory_order_relaxed);
        const unsigned end=in.load(std::memory_order_acquire);
        while(start!=end&&data[start%slots].tag!=tag)++start;
        if(!tag||start==end||(!primed&&end-start<prefill)){
            out.store(start,std::memory_order_release);primed=false;return false;
        }
        std::memcpy(dest,data[start%slots].pcm,sizeof data[0].pcm);
        out.store(start+1,std::memory_order_release);primed=true;return true;
    }
};

// Streaming rational-rate box filter. Integrate exactly one output sample
// at a time so 44.1 kHz input never drifts at the fixed 16 kHz codec clock.
struct Downmix {
    int rate=0,phase=0,sum=0,previous=0,written=0;
    Packet block{};
    template<class Output>
    bool convert(const int16_t *src,int n,int channels,int hz,Output &output){
        if(hz<8000||hz>48000||(channels!=1&&channels!=2)||n<1||n>1152)return false;
        if(rate!=hz){rate=hz;sum=phase=previous=0;}
        for(int i=0;i<n;i++){
            int mono=*src++;
            if(channels==2)mono=(mono+int(*src++))/2;
            const int value=rate>=32000?(mono+previous)/2:mono;
            previous=mono;
            int time=sampleRate;
            while(time){
                const int take=(rate-phase)<time?rate-phase:time;
                time-=take;sum+=value*take;phase+=take;
                if(phase==rate){
                    block.pcm[written++]=int16_t(sum/rate);
                    phase=sum=0;
                    if(written==quantum){
                        written=0;
                        if(!output(block))return false;
                    }
                }
            }
        }
        return true;
    }
};

// Servers sometimes insert ICY metadata despite a request for plain MP3.
// Skip it without allocating, displaying or storing titles or tracking IDs.
struct Icy {
    int interval=0,until=0,skip=0;
    bool configure(int bytes){
        if(bytes<0||bytes>1<<24)return false;
        interval=until=bytes;skip=0;return true;
    }
    int strip(uint8_t *buf,int size){
        if(!interval)return size;
        int pos=0,kept=0;
        while(pos<size){
            if(skip){
                int n=skip<size-pos?skip:size-pos;
                skip-=n;pos+=n;
            }else if(!until){
                skip=16*buf[pos++];until=interval;
            }else{
                int n=until<size-pos?until:size-pos;
                if(kept!=pos)std::memmove(buf+kept,buf+pos,n);
                kept+=n;pos+=n;until-=n;
            }
        }
        return kept;
    }
};

struct Stream {
    mp3dec_t mp3{};
    Icy icy;
    Downmix mix;
    int used=0,bad=0;
    unsigned frames=0;
    int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]{};
    uint8_t encoded[6144]{};
    explicit Stream(unsigned tag){
        mp3dec_init(&mp3);mix.block.tag=tag;
    }
    template<class Output>
    bool feed(uint8_t *bytes,int length,Output &output){
        if(length<0||length>2048)return false;
        const int n=icy.strip(bytes,length);
        if(used+n>int(sizeof encoded))return false;
        std::memcpy(encoded+used,bytes,n);used+=n;
        int consumed=0;
        while(used-consumed>=4096){
            mp3dec_frame_info_t info{};
            int samples=mp3dec_decode_frame(&mp3,encoded+consumed,used-consumed,pcm,&info);
            if(info.frame_bytes<0||info.frame_bytes>used-consumed)return false;
            if(samples>0){
                if(info.frame_bytes==0||info.layer!=3)return false;
                if(!mix.convert(pcm,samples,info.channels,info.hz,output))return false;
                ++frames;bad=0;
                consumed+=info.frame_bytes;
            }else{
                // Preserve a split sync header and up to one incomplete frame.
                int step=info.frame_bytes;
                if(step==0||step>used-consumed-1600)step=used-consumed-1600;
                consumed+=step;bad+=step;if(bad>16384)return false;
            }
        }
        used-=consumed;
        if(consumed)std::memmove(encoded,encoded+consumed,used);
        return true;
    }
};
}
