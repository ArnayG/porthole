#pragma once
#include "voice_intent.hpp"
#include "wake_pattern.hpp"

namespace willow {
// Six synthetic voices for each of 18 short commands. These are normalized
// spectral envelopes, not audio. Only consulted *after* a command window
// was opened. They cannot wake the TV, set a duration or start a recording.
struct Shortcuts {
    using C=port::Command;
    struct Reference {uint16_t id; telly::Pattern sample;};
    inline static constexpr Reference clips[]={
        #include "short_templates.inc"
    };
    static_assert(sizeof clips / sizeof clips[0]==108);
    struct Nearest {
        C answer=C::Invalid;
        int best=100000,second=100000;
        void offer(C key,int d){
            if(d<best){
                if(key!=answer)second=best;
                answer=key;best=d;
            }else if(answer!=key && d<second)second=d;
        }
    };
    static Nearest compare(const telly::Pattern& target){
        Nearest found;
        if(!target.valid())return found;
        for(auto &item:clips){
            int a=target.duration,b=item.sample.duration;
            if(10*a<5*b||5*a>10*b)continue;
            found.offer(C(item.id),telly::distance(item.sample,target));
        }
        return found;
    }
    static C choose(C primary,const Nearest& n,timer_words::Token raw){
        // Never overwrite an explicit timer duration, a named stop command,
        // or an unrelated action. An acoustically close and distinct second
        // word can disambiguate an early plain "stop" graph hit.
        if(n.answer==C::Invalid)return primary;
        const int margin=n.second-n.best;
        const bool stopping=primary==C::Stop||raw.find("STnP")!=raw.npos||raw.find("KaNS")!=raw.npos;
        if(primary!=C::Invalid && primary!=C::Missed && primary!=C::Stop)return primary;
        if(stopping && n.best<485 && margin>=42 &&
           (n.answer==C::StopRain||n.answer==C::Cancel||n.answer==C::StopBreathing))return n.answer;
        if(primary==C::Stop)return primary;
        if(n.answer==C::Breathe && raw.find("BR")!=raw.npos && n.best<540 && margin>65)return C::Breathe;
        if(n.answer==C::AskDuration && raw.find("Ti")!=raw.npos && n.best<450 && margin>65)return C::AskDuration;
        if(n.best>385||margin<62)return primary;
        if(n.answer==C::Breathe||n.answer==C::AskDuration||n.answer==C::Rain)return n.answer;
        // Require corroborating speech before a fallback can end a timer.
        if(stopping)return n.answer;
        return primary;
    }
    telly::Extractor audio{};
    telly::Pattern latest{},part{};
    int16_t window[telly::slice/2]{};
    int filled=0,at=0;
    bool evaluated=false;
    Nearest nearest{};
    void reset(){
        audio.reset();latest={};part={};filled=at=0;evaluated=false;nearest={};
        std::memset(window,0,sizeof window);
    }
    void observe(const int16_t *data,int n,int total){
        for(int j=0;j<n;j++){
            window[filled++]=data[j];
            if(filled==telly::slice/2){
                filled=0;
                if(audio.push(window,part)){
                    latest=part;at=total-n+j+1;evaluated=false;
                }
            }
        }
    }
    C refine(C primary,const char *raw,int lastHeard){
        if(!latest.valid()||lastHeard>at+800)return primary;
        if(primary!=C::Invalid&&primary!=C::Missed&&primary!=C::Stop)return primary;
        if(!evaluated){nearest=compare(latest);evaluated=true;}
        return choose(primary,nearest,raw);
    }
};
}
