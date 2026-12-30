#include "timer_graph.hpp"
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <random>
#include <string>
using namespace willow::timer_words;
void check(const std::string &s,int expected,bool text=true){
    int n=parse(s.c_str(),s.size()+1,text);
    if(n!=expected){std::fprintf(stderr,"[%s] expected %d got %d\n",s.c_str(),expected,n);std::abort();}
}
int main(){
    const int total=addTimerCommands([](int id,const char *s,const char *phon){
        const int seconds=graphSeconds(id);
        assert(seconds>=1&&seconds<=limit&&std::strlen(s)<64&&std::strlen(phon)<64);
        check(s,seconds);check(phon,seconds,false);
        return true;
    },[](){});
    assert(total==timerPhrases);
    for(int second=1;second<=limit;++second){
        for(bool en:{true,false}){
            bool first=true;
            std::string text=en?"set a timer for ":"SfT c TiMk Fk ";
            for(int scale:{3600,60,1}){
                int q=second/scale%60;
                if(!q)continue;
                if(!first)text+=en?" and ":" cND ";
                char n[32];spell(q,n,en);
                text+=n;
                text+=en?(scale==3600?" hour":scale==60?" minute":" second"):
                      (scale==3600?" tk":scale==60?" MgNcT":" SfKcND");
                if(q!=1)text+=en?"s":(scale==60?"S":"Z");
                first=false;
            }
            check(text,second,en);
        }
    }
    check("fT c F vRm MgNcT TiMk",180,false);
    check("SfT c TiMk FeR FeR MgNcTS",240,false);
    check("cN tk cN FgFTmN MgNcTS",4500,false);
    check("please set a twenty-three minute timer",1380);
    check("2h 30m 5s",9005);
    check("1h20min",4800);
    check("24 hours and one second",tooLong);
    check("eighty six thousand four hundred seconds",limit);
    check("1 second please",1);
    check("one and a quarter hours",4500);
    check("three quarters of an hour",2700);
    check("two and a half hours",9000);
    check("timer",ask);
    check("set a timer for",ask);
    check("set a timer for seven",unclear);
    check("set a zero minute timer",unclear);
    check("86401 seconds",tooLong);
    check("one hundred thousand seconds",unknown);
    for(auto s:{"","00","cancel my timer","not a timer","60 seconds later","sixty fifteen minutes","0s","five","-2 minutes","1.5 hours","two hours and","three minutes 90 seconds","one min and four","0 minutes 2 seconds","six minutes three minutes","eighty seconds two minutes","1h 0", "12 h -3 min"}){
        assert(english(s,std::strlen(s)+1)<=0);
    }
    check("999999999999999999999999 seconds",tooLong);
    check("a second and a half",unknown);
    assert(parse(nullptr,3)==unknown);
    assert(parse("To MgNcTS",9)==unknown);
    std::mt19937 gen(31);
    for(unsigned i=0;i<15000;i++){
        char raw[256];
        for(auto &c:raw)c=char(gen()%128);
        int n=parse(raw,gen()%257,(i&1)!=0);
        assert(n>=unclear&&n<=limit);
    }
    check("seven minutes",420);
    check("set a timer for ninety seconds",90);
    check("an hour and a half",5400);
    check("set a seven minute timer",420);
    check("set a timer for two minutes and thirty seconds",150);
    check("set a timer",-1);
    check("two minutes and thirty seconds",150);
    check("forty five seconds",45);
    check("set a twenty three minute timer",1380);
    check("start a timer for one hour and fifteen minutes",4500);
    check("set a timer for one minute",60);
    check("fifteen second timer",15);
    check("set a ten minute timer",600);
    check("set a timer for twenty five minutes",1500);
    check("ten seconds",10);
    check("one hour",3600);
    check("ninety seconds",90);
    check("five minutes",300);
    check("set a timer for half an hour",1800);
    check("set a timer for forty five seconds",45);
    check("set a thirty second timer",30);
    check("three minutes",180);
    check("a minute and a half",90);
    check("one minute thirty seconds",90);
    check("set a timer for twelve minutes",720);
    check("twenty three minutes",1380);
    check("set a timer for seven minutes",420);
    check("thirty seconds",30);
    check("four hours",14400);
    check("eight minutes",480);
    check("two hours, ten minutes and nine seconds",7809);
    check("sixteen minutes",960);
    check("fifty seconds",50);
    check("start a timer for an hour",3600);
    check("set a timer for a hundred and twenty seconds",120);
    check("eleven minutes",660);
    check("sixty seconds",60);
    check("set a timer for one hour and a half",5400);
    check("twenty minutes",1200);
    check("one second",1);
    check("set a timer for ten minutes and thirty seconds",630);
    check("two minutes",120);
    check("eight seconds",8);
    check("five seconds",5);
    check("twelve hours",43200);
    check("set a timer for one hundred minutes",6000);
    check("thirty three minutes",1980);
    check("fourteen minutes",840);
    check("seven minutes and forty two seconds",462);
    check("thirty five seconds",35);
    check("seven and a half minutes",450);
    check("one hour, two minutes and three seconds",3723);
    check("set a timer for twenty four hours",86400);
    check("twenty five hours",-2);
    check("one hour and five minutes",3900);
    std::printf("PASS all 86,400 durations in English and phonemes, %d graph aliases, natural phrasing, invalid input and 15,000 bounded parser cases.\n",total);
}
