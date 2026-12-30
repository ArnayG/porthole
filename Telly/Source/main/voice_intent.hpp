#pragma once
#include "world.hpp"
#include "timer_graph.hpp"

namespace willow {
// Scored graph matches and the raw phoneme path are complementary. Short
// commands need an endpoint too. For example "stop" can become "stop rain".
struct Intent {
    using C=port::Command;
    timer_words::Result time{};
    C fixed=C::Invalid;
    static C shortForm(timer_words::Token raw){
        using timer_words::Token;
        while(!raw.empty()&&raw.front()==' ')raw.remove_prefix(1);
        while(!raw.empty()&&raw.back()==' ')raw.remove_suffix(1);
        if(raw.empty())return C::Invalid;
        if(raw=="RgZoM"||raw=="RmZoM")return C::Resume;
        if(raw=="PeZ")return C::Pause;
        bool stop=false,radio=false,timer=false,rain=false,breathe=false,off=false,play=false,other=false;
        int words=0;
        while(!raw.empty()&&++words<8){
            auto i=raw.find(' ');auto x=raw.substr(0,i);
            if(x=="STcB"||x=="KaNS"||x=="STnP"||x=="STaP"||x=="TnP"||x=="SnP"||x=="STn"||x=="KaNScL")stop=true;
            else if(x=="eF"||x=="nF")off=true;
            else if(x=="PLd"||x=="STnRT"||x=="STaRT")play=true;
            else if(x=="RdDmb"||x=="RdDmo"||x=="RdDgb"||x=="RdDgO")radio=true;
            else if(x=="RdN"||x=="Rd"||x=="RdNZ")rain=true;
            else if(x=="BRmJ"||x=="BRmv"||x=="BRmD"||x=="BRmZ"||
                    x=="BRm"||x=="BRmZjk"||x=="BRmJgG"||x=="BRmvgG"||x=="BRmjgG")breathe=true;
            else if(x=="TiMk"||x=="TiMr")timer=true;
            else if(x!=""&&x!="WgJ"&&x!="Wgj"&&x!="Wgv"&&x!="WgD"&&x!="Mm"&&x!="jc"&&x!="c"&&
                    x!="f"&&x!="SfT"&&x!="fT"&&x!="StNDZ"&&x!="StNZ"&&x!="PLmZ")other=true;
            if(i==Token::npos)break;
            raw.remove_prefix(i+1);
        }
        if(words>=8||other)return C::Invalid;
        if(radio)return stop||off?C::StopRadio:play?C::PlayRadio:C::Invalid;
        if(stop||off)return rain?C::StopRain:breathe?C::StopBreathing:timer?C::Cancel:C::Stop;
        if(breathe)return C::Breathe;
        if(rain)return C::Rain;
        if(timer&&!play)return C::AskDuration;
        return C::Invalid;
    }
    void observe(int id,const char *raw,size_t n){
        if((id>0&&id<=int(C::AskDuration))||id==int(C::Stop)||id==int(C::StopRain)||id==int(C::StopBreathing)||
           (id>=int(C::StopRadio)&&id<=int(C::RadioSleep)))
            fixed=C(id);
        time.observe(raw,n,id);
    }
    C heard(bool settled,int first,int last)const{
        const auto answer=resolve(settled);
        // Very short unitless fragments such as "seven" can otherwise
        // resemble scored phrases ending in "seconds".
        if(port::requestedSeconds(answer)>0 && first && last-first<8000 &&
           time.raw[0] && timer_words::parse(time.raw,sizeof time.raw)<=0)
            return C::RetryDuration;
        return answer;
    }
    C resolve(bool settled)const{
        using namespace timer_words;
        const C shortCommand=shortForm(time.raw);
        // Specific stop commands always win over the general stop word.
        if(shortCommand==C::StopRadio)return shortCommand;
        if(fixed>=C::StopRadio&&fixed<=C::RadioSleep)return fixed;
        if(shortCommand==C::StopRain||shortCommand==C::StopBreathing||shortCommand==C::Cancel)
            return shortCommand;
        if(fixed==C::StopRain||fixed==C::StopBreathing||fixed==C::Cancel)return fixed;
        if(shortCommand==C::Breathe)return C::Breathe;
        if(fixed==C::Stop||shortCommand==C::Stop)return C::Stop;
        int duration=time.resolve();
        if(duration>0||duration==tooLong)return port::timerCommand(duration);
        if(fixed!=C::Invalid && fixed!=C::AskDuration)return fixed;
        if(shortCommand!=C::Invalid)return shortCommand;
        if(duration==ask||(fixed==C::AskDuration&&duration==unknown))return C::AskDuration;
        if((duration==unclear||fixed==C::AskDuration)&&settled)return C::RetryDuration;
        return C::Invalid;
    }
};
}
