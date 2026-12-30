#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include "vendor/minimp3.h"
#include "track.hpp"

namespace broadcast {
// One producer (the TLS/decoder task) and one consumer (the codec task).
// A tag per 10 ms packet prevents old audio leaking across retunes.
constexpr int sampleRate=16000, quantum=160;
struct Packet { unsigned tag; int16_t pcm[quantum]; };
// One receiver task produces timed labels. The UI drains them after the
// audio consumer passes the corresponding 10 ms block. The I2S task does
// no extra work and never reads or copies title strings. Session IDs keep
// an earlier station's text from escaping across a retune.
struct Titles {
    static constexpr unsigned slots=8;
    struct Change {unsigned tag,after;port::Track track;};
    Change events[slots]{};
    std::atomic<unsigned> in{0},out{0};
    bool post(unsigned tag,unsigned after,const port::Track &track){
        unsigned i=in.load(std::memory_order_relaxed);
        if(i-out.load(std::memory_order_acquire)>=slots)return false;
        events[i%slots]={tag,after,track};
        in.store(i+1,std::memory_order_release);return true;
    }
    bool read(unsigned tag,unsigned played,port::Track &track){
        unsigned i=out.load(std::memory_order_relaxed);
        const unsigned end=in.load(std::memory_order_acquire);
        bool found=false;
        while(i!=end){
            const Change &e=events[i%slots];
            if(tag&&tag==e.tag){
                if(played-e.after>UINT32_MAX/2)break;
                track=e.track;found=true;
            }
            ++i;
        }
        out.store(i,std::memory_order_release);
        return found;
    }
};
struct Pipe {
    Titles titles;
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

// ICY inserts a length byte after every interval of MPEG data. A zero
// byte means unchanged. A nonzero block is N*16 bytes including padding.
// Keep the single bounded scratch area in the existing PSRAM decoder.
struct Icy {
    int interval=0,until=0,remaining=0,filled=0;
    char bytes[255*16]{};
    port::Track next{};
    bool configure(int length){
        if(length<0||length>1<<24)return false;
        interval=until=length;remaining=filled=0;next={};return true;
    }
    template<class Label>
    int strip(uint8_t *buf,int size,Label notify){
        if(!interval)return size;
        int pos=0,kept=0;
        while(pos<size){
            if(remaining){
                int n=remaining<size-pos?remaining:size-pos;
                std::memcpy(bytes+filled,buf+pos,n);
                filled+=n;remaining-=n;pos+=n;
                if(!remaining&&port::titles::parseBlock(bytes,filled,next))notify(kept,next);
            }else if(!until){
                remaining=16*buf[pos++];until=interval;filled=0;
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
    port::Track current{};
    bool announce=true;
    // Several metadata boundaries can fall inside the 6144-byte compressed
    // lookahead. Retain each change until its MPEG frame reaches the mixer.
    // The smallest interval observed on this dial is 1024 bytes. Cap the
    // backlog on unusual feeds, retaining the newest update on overflow.
    static constexpr unsigned capacity=8;
    struct Label {unsigned at;port::Track value;};
    Label labels[capacity]{};
    unsigned first=0,count=0,position=0;
    void schedule(unsigned at,const port::Track &value){
        const auto &last=count?labels[(first+count-1)%capacity].value:current;
        if(last==value)return;
        if(count==capacity)--count;
        labels[(first+count)%capacity]={at,value};
        ++count;
    }
    void apply(unsigned at){
        while(count&&at-labels[first].at<UINT32_MAX/2){
            current=labels[first].value;announce=true;
            first=(first+1)%capacity;--count;
        }
    }
    unsigned frames=0;
    int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]{};
    uint8_t encoded[6144]{};
    explicit Stream(unsigned tag){
        mp3dec_init(&mp3);mix.block.tag=tag;
    }
    template<class Output>
    bool feed(uint8_t *bytes,int length,Output &output){
        if(length<0||length>2048)return false;
        const int n=icy.strip(bytes,length,[&](int relative,const port::Track &value){
            schedule(position+unsigned(used+relative),value);
        });
        if(used+n>int(sizeof encoded))return false;
        std::memcpy(encoded+used,bytes,n);used+=n;
        int consumed=0;
        while(used-consumed>=4096){
            mp3dec_frame_info_t info{};
            int samples=mp3dec_decode_frame(&mp3,encoded+consumed,used-consumed,pcm,&info);
            if(info.frame_bytes<0||info.frame_bytes>used-consumed)return false;
            if(samples>0){
                if(info.frame_bytes==0||info.layer!=3)return false;
                apply(position+unsigned(consumed+info.frame_bytes));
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
        position+=unsigned(consumed);
        used-=consumed;
        if(consumed)std::memmove(encoded,encoded+consumed,used);
        return true;
    }
};
}
