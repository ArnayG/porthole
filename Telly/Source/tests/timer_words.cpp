#include "timer_words.hpp"
#include <cassert>
#include <cstring>
#include <string>
using namespace willow::timer_words;
int main(){
    const auto parse=[](const std::string &s){return minutes(s.c_str(),s.size()+1);};
    for(int i=1;i<=60;++i){
        char n[32];spell(i,n);
        assert(parse(std::string(n)+" MgNcT TiMk")==i);
        assert(parse(" SfT c "+std::string(n)+" MgNcT TiMk  ")==i);
        assert(parse(" SfD c TiMk FeR "+std::string(n)+" MgNcTS")==i);
        assert(parse(" TiMk Fk "+std::string(n)+" MgNcT")==i);
        assert(parse(" SfD c "+std::string(n)+" MgNcT TiM")==i);
        assert(parse(std::string(n)+" MgNcTS")==0);
        assert(parse(std::string(n)+" TiMk")==0);
        assert(parse("TiMk FeR "+std::string(n))==0);
        assert(parse(std::string(n)+" MgNcT TiMk gZ")==0);
    }
    assert(parse("SfD c TiMk FeR TWfNTm vRm MgNcTS")==23);
    assert(parse("fT c F vRm MgNcT TiMk")==3);
    assert(parse("SfD c FiV MgNcT TiMk")==5);
    assert(parse(" SgKSTm MgNcT TiMk")==60);
    for(auto bad:{"","a","   ","KgNSL WcN MgNcT TiMk","F SfVcN MgNcT TiMk","PLmZ RmMiND Mm",
                    "SfDcN c MgNcT TiM","vRm","TiMk FeR MgNcTS","SgKSTm WcN MgNcT TiMk",
                    "TWfNTm TWfNTm MgNcT TiMk","ZmRb MgNcT TiMk","TiMk FeR gN vRm MgNcT",
                    "NAT vRm MgNcT TiMk","SfT c vRm SfcKcND TiMk","TiMk FeR vRm OWRZ",
                    "SfT c MgNcT TiMk","SfT c TiMk","a b c d e f g h i j k l","SfT c vRm MgNcT"})
        assert(parse(bad)==0);
    assert(!minutes(nullptr,400));
    const char f[]=" SfT c FiV MgNcT TiMk";
    assert(!minutes(f,sizeof(f)-1));
    unsigned r=1;
    char fuzz[256];
    for(int i=0;i<15000;i++){
        for(auto &v:fuzz){r=r*1664525+1013904223;v=char((r>>24)&63);}
        int m=minutes(fuzz,(r%256)+1);
        assert(m>=0&&m<=60);
    }
    puts("PASS timer grammar, 60 durations in both word orders, 15,000 bounded malformed inputs");
}
