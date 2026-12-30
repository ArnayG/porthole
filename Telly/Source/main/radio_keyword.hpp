#pragma once
#include "wake_pattern.hpp"

namespace telly::air {
// A streaming, quantized keyword pair for full-duplex playback.
// A stop word needs an open command window. A single-breath request has
// to pass the separate name, stop and whole-phrase checks.
#include "radio_weights.inc"
namespace together {
#include "radio_pair.inc"
}
struct Evidence { float wake,stop; };
enum class Word : uint8_t { None, Name, Stop, Complete };
class Keywords {
    static constexpr int length=128;
    static_assert(sizeof(Frame)==channels && channels==18);
    static_assert(sizeof(w0)==18*16*5 && sizeof(w1)==16*24*5 &&
                  sizeof(w2)==24*28*5 && sizeof(w3)==28*32*3 && sizeof(w4)==160*3);
    static_assert(sizeof(together::w0)==sizeof(w0) && sizeof(together::w1)==sizeof(w1) &&
                  sizeof(together::w2)==sizeof(w2) && sizeof(together::w3)==28*32*5 &&
                  sizeof(together::w4)==256*3);
    alignas(16) Frame history[length]{};
    alignas(16) int8_t a[64*16]{},b[32*24]{};
    int16_t sliceIn[slice]{};
    int used=0,skip=0,follow=0,confirmation=0;
    Evidence prior{-100,-100};
    static float dot(const int8_t* x,const int8_t *w,int nc){
        int v=0;
        for(int j=0;j<nc;++j)v+=int(x[j])*w[j];
        return float(v);
    }
    static void layer(const int8_t *x,int8_t *out,const int8_t *w,const float *g,const float *bias,
                      int frames,int inCh,int outCh,int k){
        for(int t=0;t<frames;t+=2){
            const int begin=t-k/2;
            int first=begin<0?-begin:0;
            int count=(begin+k>frames?frames-begin:k)-first;
            auto *p=x+inCh*(begin+first);
            for(int i=0;i<outCh;i++){
                float y=dot(p,w+(i*k+first)*inCh,inCh*count)*g[i]+bias[i];
                *out++=int8_t(bound(int(y+.5f),0,127));
            }
        }
    }
    Evidence run(){
        layer(reinterpret_cast<const int8_t*>(history+length-80),a,w0,g0,b0,80,18,16,5);
        layer(a,b,w1,g1,b1,40,16,24,5);
        layer(b,a,w2,g2,b2,20,24,28,5);
        layer(a,b,w3,g3,b3,10,28,32,3);
        float l[3];
        for(int i=0;i<3;i++)l[i]=dot(b,w4+i*160,160)*g4[i]+b4[i];
        return {l[1]-(l[0]>l[2]?l[0]:l[2]),l[2]-(l[0]>l[1]?l[0]:l[1])};
    }
    // A second, longer view only runs briefly after a plausible name.
    // It distinguishes the entire stop request from other named phrases.
    struct PhraseEvidence {float otherRadio,stop;};
    PhraseEvidence full(){
        layer(reinterpret_cast<const int8_t*>(history),a,together::w0,together::g0,together::b0,128,18,16,5);
        layer(a,b,together::w1,together::g1,together::b1,64,16,24,5);
        layer(b,a,together::w2,together::g2,together::b2,32,24,28,5);
        layer(a,b,together::w3,together::g3,together::b3,16,28,32,5);
        float l[3];
        for(int i=0;i<3;i++)l[i]=dot(b,together::w4+i*256,256)*together::g4[i]+together::b4[i];
        return {l[2]-(l[0]>l[1]?l[0]:l[1]),l[1]-(l[0]>l[2]?l[0]:l[2])};
    }
    PhraseEvidence previousPair{-100,-100};
public:
    void reset(){
        used=skip=follow=confirmation=0;prior={-100,-100};previousPair={-100,-100};
        std::memset(history,0,sizeof history);
        std::memset(sliceIn,0,sizeof sliceIn);
        std::memset(a,0,sizeof a);std::memset(b,0,sizeof b);
    }
    // 10 ms in. An 80 ms stride keeps speech work off the audio task.
    Word push(const int16_t *in,Extractor &mel,int strength,Evidence *debug=nullptr){
        std::memcpy(sliceIn+used,in,sizeof(int16_t)*(slice/2));
        used+=slice/2;
        if(used<slice)return Word::None;
        used=0;
        std::memmove(history,history+1,sizeof(Frame)*(length-1));
        mel.feature(sliceIn,history[length-1]);
        if(++skip<4)return Word::None;
        skip=0;
        const auto l=run();
        if(debug)*debug=l;
        // Demand two successive predictions, 80 ms apart. A station
        // change or a single noisy syllable cannot set this state alone.
        const float margin=4.45f-1.1f*bound(strength,0,2);
        const float end=2.05f-.25f*bound(strength,0,2);
        Word found=Word::None;
        if(l.wake>=margin && prior.wake>=margin)found=Word::Name;
        if(l.stop>=end && prior.stop>=end)found=Word::Stop;
        // A softer first-stage name starts a short verification window,
        // never an action. A whole-phrase match still needs recent local
        // support for "stop radio". This filters "stop rain" and "stop timer".
        if(confirmation>0)--confirmation;
        if(l.stop>=.1f && prior.stop>=-.6f)confirmation=4;
        if(follow>0){
            if(follow<=24){
                auto entire=full();
                if(confirmation>0 && entire.stop>=2.2f && previousPair.stop>=2.2f)found=Word::Complete;
                if(found==Word::Stop && (entire.otherRadio>=1 || previousPair.otherRadio>=1))found=Word::None;
                previousPair=entire;
            }
            if(--follow==0)previousPair={-100,-100};
        }
        if(!follow && l.wake>-.7f && prior.wake>-.7f)follow=27;
        prior=l;
        return found;
    }
};
}
