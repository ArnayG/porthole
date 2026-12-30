#pragma once
#include "timer_words.hpp"
#include <cstring>

namespace willow::timer_words {
// The compact MultiNet graph boosts common phrases. Its IDs are local to
// the recognizer, never durations. A complete raw phrase can describe any
// supported combination of hours, minutes and seconds.
inline constexpr int minutesBase=30, secondsBase=90, hoursBase=150;
inline constexpr int extraBase=175;
inline constexpr int extra[]={90,120,90*60,1800,5400,90,30,900,3600,60,90,150,4500,90,150,5400};
constexpr int graphSeconds(int id){
    if(id>minutesBase&&id<=secondsBase)return (id-minutesBase)*60;
    if(id>secondsBase&&id<=hoursBase)return id-secondsBase;
    if(id>hoursBase&&id<=hoursBase+24)return (id-hoursBase)*3600;
    if(id>=extraBase&&id<extraBase+int(sizeof(extra)/sizeof(extra[0])))return extra[id-extraBase];
    return 0;
}
constexpr int timerPhrases=28+60+60+24+21+12+16;
template<class Register,class Yield>
int addTimerCommands(Register add,Yield yield){
    int count=0;
    char phrase[64],phones[64],n[32],ph[32];
    auto reg=[&](int id,const char *text,const char *sound){
        if(add(id,text,sound))++count;
    };
    for(int i=1;i<=60;i++){
        spell(i,n,true);spell(i,ph);
        const char *s=i==1?"":"s",*z=i==1?"":"Z",*ss=i==1?"":"S";
        if(i<=20||i%5==0){
            std::snprintf(phrase,sizeof phrase,"set a %s minute timer",n);
            std::snprintf(phones,sizeof phones,"SfT c %s MgNcT TiMk",ph);
            reg(minutesBase+i,phrase,phones);
        }
        std::snprintf(phrase,sizeof phrase,"%s minute%s",n,s);
        std::snprintf(phones,sizeof phones,"%s MgNcT%s",ph,ss);
        reg(minutesBase+i,phrase,phones);
        std::snprintf(phrase,sizeof phrase,"%s second%s",n,s);
        std::snprintf(phones,sizeof phones,"%s SfKcND%s",ph,z);
        reg(secondsBase+i,phrase,phones);
        if(i<=24){
            std::snprintf(phrase,sizeof phrase,"%s hour%s",n,s);
            std::snprintf(phones,sizeof phones,"%s tk%s",ph,z);
            reg(hoursBase+i,phrase,phones);
        }
        if(i<=15||i==20||i==25||i==30||i==40||i==45||i==60){
            std::snprintf(phrase,sizeof phrase,"set a timer for %s minute%s",n,s);
            std::snprintf(phones,sizeof phones,"SfT c TiMk Fk %s MgNcT%s",ph,ss);
            reg(minutesBase+i,phrase,phones);
        }
        if(i<=3||i==5||i==10||i==15||i==20||i==25||i==30||i==40||i==45||i==50){
            std::snprintf(phrase,sizeof phrase,"set a %s second timer",n);
            std::snprintf(phones,sizeof phones,"SfT c %s SfKcND TiMk",ph);
            reg(secondsBase+i,phrase,phones);
        }
        yield();
    }
    reg(extraBase,  "ninety seconds",        "NiNTm SfKcNDZ");
    reg(extraBase+1,"one hundred twenty seconds","WcN hcNDRcD TWfNTm SfKcNDZ");
    reg(extraBase+2,"ninety minutes",        "NiNTm MgNcTS");
    reg(extraBase+3,"half an hour",          "haF cN tk");
    reg(extraBase+4,"an hour and a half",   "cN tk cND c haF");
    reg(extraBase+5,"a minute and a half",  "c MgNcT cND c haF");
    reg(extraBase+6,"half a minute",        "haF c MgNcT");
    reg(extraBase+7,"a quarter of an hour", "c KWeRTk cV cN tk");
    reg(extraBase+8,"set a timer for an hour","SfT c TiMk Fk cN tk");
    reg(extraBase+9,"set a timer for a minute","SfT c TiMk Fk c MgNcT");
    reg(extraBase+10,"one minute thirty seconds","WcN MgNcT vkTm SfKcNDZ");
    reg(extraBase+11,"two minutes thirty seconds","To MgNcTS vkTm SfKcNDZ");
    reg(extraBase+12,"one hour and fifteen minutes","WcN tk cND FgFTmN MgNcTS");
    reg(extraBase+13,"one minute and thirty seconds","WcN MgNcT cND vkTm SfKcNDZ");
    reg(extraBase+14,"two minutes and thirty seconds","To MgNcTS cND vkTm SfKcNDZ");
    reg(extraBase+15,"one hour and a half","WcN tk cND c haF");
    return count;
}

// MultiNet clears the raw path when a graph phrase fires. Keep a bounded
// copy of the complete utterance as it develops, including the preceding
// number and units. Only a single processing task owns this state.
struct Result {
    char raw[256]{};
    int match=0;
    bool overflow=false,split=false;
    void observe(const char *p,size_t size,int id){
        if(int recognized=graphSeconds(id)){
            if(match&&match!=recognized)split=true;
            match=recognized;
        }
        if(!p||!*p)return;
        size_t n=0;while(n<size&&p[n])++n;
        if(n>=size||n>=sizeof raw){overflow=true;return;}
        if(n>=std::strlen(raw))std::memcpy(raw,p,n+1);
    }
    int resolve()const{
        if(overflow)return unclear;
        int n=parse(raw,sizeof raw);
        if(n==tooLong)return tooLong;
        if(n>0){
            // The graph can fire on the final unit alone. A compound path
            // with all its units is more informative than that suffix.
            if(split&&n<=match)return unclear;
            return n;
        }
        if(split)return unclear;
        Token t(raw);
        const auto minute=t.find("MgN"),hour=t.find("tk"),second=t.find("SfK");
        const int units=int(minute!=Token::npos)+int(hour!=Token::npos)+int(second!=Token::npos);
        const bool tail=t.find("ND ")!=Token::npos||t.find(" gN ")!=Token::npos||
                        t.find(" jaN ")!=Token::npos||
                        (t.size()>=3 && t.substr(t.size()-3)=="cND");
        // Never replace two partly decoded groups with the graph's last
        // number. Ask again rather than shortening the user's countdown.
        if(units>1||tail)return unclear;
        if(match){
            if((hour!=Token::npos&&match<3600)||(minute!=Token::npos&&match<60))return unclear;
            return match;
        }
        if(n==ask)return ask;
        return units||n==unclear?unclear:unknown;
    }
};
}
