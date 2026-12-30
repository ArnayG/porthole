#pragma once
#include <cstddef>
#include <cstdio>
#include <string_view>

namespace willow::timer_words {
// MultiNet7 English phones. Runtime G2P for MINUTE often yields the
// adjective (MgNoT). Here we mean the unit of time (MgNcT).
inline constexpr const char *small[]={
    "ZmRb","WcN","To","vRm","FeR","FiV","SgKS","SfVcN","dT","NiN",
    "TfN","gLfVcN","TWfLV","vkTmN","FeRTmN","FgFTmN","SgKSTmN","SfVcNTmN","dTmN","NiNTmN"};
inline constexpr const char *tens[]={"","","TWfNTm","vkTm","FeRTm","FgFTm","SgKSTm"};

inline void spell(int n,char (&out)[32]){
    if(n<1||n>60){out[0]=0;return;}
    if(n<20)std::snprintf(out,sizeof out,"%s",small[n]);
    else std::snprintf(out,sizeof out,"%s%s%s",tens[n/10],n%10?" ":"",n%10?small[n%10]:"");
}

using Token=std::string_view;
inline int number(const Token *parts,int size){
    if(size==1){
        for(int i=1;i<20;++i)if(parts[0]==small[i])return i;
        for(int i=2;i<=6;++i)if(parts[0]==tens[i])return 10*i;
    }
    if(size==2){
        for(int i=2;i<=5;++i)if(parts[0]==tens[i]){
            for(int j=1;j<10;++j)if(parts[1]==small[j])return 10*i+j;
        }
    }
    return 0;
}
// An exact, small grammar for well-formed results that fall below the
// large command graph's threshold. Use the full utterance. Never silently
// shorten e.g. "sixty one" to "one", or accept a number without both units.
inline int minutes(const char *data,std::size_t capacity){
    if(!data || !capacity)return 0;
    Token t[10];
    int count=0;
    std::size_t pos=0;
    while(pos<capacity && data[pos]){
        if(data[pos]==' '){++pos;continue;}
        if(count==10)return 0;
        auto start=pos;
        while(pos<capacity && data[pos] && data[pos]!=' ')++pos;
        t[count++]=Token(data+start,pos-start);
    }
    if(pos==capacity || count<3)return 0; // no terminator, or partial
    int begin=0;
    if(t[0]=="SfT" || t[0]=="SfD" || t[0]=="fT" || t[0]=="STaRT"){
        ++begin;
        if(t[begin]=="c" || t[begin]=="d")++begin;
    }
    if(count-begin<3)return 0;
    const auto timer=[](Token x){return x=="TiMk"||x=="TiM";};
    const auto unit=[](Token x){return x=="MgNcT"||x=="MgNgT";};
    const Token last=t[count-1];
    if(timer(last) && unit(t[count-2])){
        // Some accents split a leading dental fricative into two sounds.
        if(t[begin]=="F" && t[begin+1].front()=='v')++begin;
        return number(t+begin,count-2-begin);
    }
    if(timer(t[begin]) && (t[begin+1]=="FeR"||t[begin+1]=="Fk") &&
       (unit(last)||last=="MgNcTS"||last=="MgNgTS"))
        return number(t+begin+2,count-3-begin);
    return 0;
}
}
