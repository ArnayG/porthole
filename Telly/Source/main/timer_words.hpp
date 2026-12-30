#pragma once
#include <cstddef>
#include <cstdio>
#include <string_view>

// The English MultiNet model exposes phonemes as well as the closest
// command in its phrase list. Decode amounts compositionally. A list of
// commands alone cannot represent 86,400 distinct timer durations.
namespace willow::timer_words {
inline constexpr int limit=24*60*60;
inline constexpr int unknown=0, ask=-1, tooLong=-2, unclear=-3;
using Token=std::string_view;
struct Name { const char *text,*phones; };
inline constexpr Name ones[]={
    {"zero","ZmRb"},{"one","WcN"},{"two","To"},{"three","vRm"},{"four","FeR"},
    {"five","FiV"},{"six","SgKS"},{"seven","SfVcN"},{"eight","dT"},{"nine","NiN"},
    {"ten","TfN"},{"eleven","gLfVcN"},{"twelve","TWfLV"},{"thirteen","vkTmN"},
    {"fourteen","FeRTmN"},{"fifteen","FgFTmN"},{"sixteen","SgKSTmN"},
    {"seventeen","SfVcNTmN"},{"eighteen","dTmN"},{"nineteen","NiNTmN"}};
inline constexpr Name tens[]={{"",""},{"",""},{"twenty","TWfNTm"},{"thirty","vkTm"},
    {"forty","FeRTm"},{"fifty","FgFTm"},{"sixty","SgKSTm"},{"seventy","SfVcNTm"},
    {"eighty","dTm"},{"ninety","NiNTm"}};

inline void spell(int n,char (&out)[32],bool english=false){
    if(n<1||n>99){out[0]=0;return;}
    auto word=[&](Name m){return english?m.text:m.phones;};
    if(n<20)std::snprintf(out,sizeof out,"%s",word(ones[n]));
    else std::snprintf(out,sizeof out,"%s%s%s",word(tens[n/10]),n%10?" ":"",n%10?word(ones[n%10]):"");
}
enum Kind : int {
    Other=100000, Set, Article, Timer, For, Hour, Minute, Second, Join, Half,
    Quarter, Of, Hundred, Thousand, Please, FourOrFor, Zero, LeadingF
};
inline int identify(Token x,bool english){
    if(english){
        if(x=="set"||x=="start")return Set;
        if(x=="timer"||x=="countdown")return Timer;
        if(x=="a"||x=="an"||x=="the")return Article;
        if(x=="for")return For;
        if(x=="and")return Join;
        if(x=="hours"||x=="hour"||x=="hr"||x=="hrs"||x=="h")return Hour;
        if(x=="minutes"||x=="minute"||x=="mins"||x=="min"||x=="m")return Minute;
        if(x=="seconds"||x=="second"||x=="secs"||x=="sec"||x=="s")return Second;
        if(x=="half")return Half;
        if(x=="quarter"||x=="quarters")return Quarter;
        if(x=="of")return Of;
        if(x=="hundred")return Hundred;
        if(x=="thousand")return Thousand;
        if(x=="please")return Please;
        if(!x.empty()&&x.front()>='0'&&x.front()<='9'){
            int value=0;
            for(char c:x){
                if(c<'0'||c>'9')return Other;
                if(value<=limit)value=value*10+c-'0';
            }
            return value==0?int(Zero):value>limit?limit+1:value;
        }
    }else{
        // On-device speech often loses the initial s, voices a t or drops
        // the t in -nty. Use whole tokens and always require a unit.
        if(x=="SfT"||x=="SfD"||x=="fT"||x=="f"||x=="Sf"||x=="jaT"||
            x=="STnRT"||x=="STaRT"||x=="STnRTcD")return Set;
        if(x=="SfcN"||x=="SfVN"||x=="SaVcN")return 7;
        if(x=="iV")return 5;
        if(x=="FgKSTmN")return 16;
        if(x=="FgFmN")return 15;
        if(x=="NiNmN")return 19;
        if(x=="WfNm"||x=="TWfNm"||x=="TWfNDm")return 20;
        if(x=="vkDm"||x=="vkdm"||x=="vkm")return 30;
        if(x=="FeRDm"||x=="FeRm")return 40;
        if(x=="FgFDm"||x=="FgFm")return 50;
        if(x=="SgKSm"||x=="SgKSDm")return 60;
        if(x=="SfVcNm"||x=="SfVcNDm")return 70;
        if(x=="dDm")return 80;
        if(x=="NiNm"||x=="NiNDm")return 90;
        if(x=="TiMk"||x=="TiM"||x=="TiMr"||x=="TiMg")return Timer;
        if(x=="c"||x=="d"||x=="cN"||x=="aN"||x=="gN"||x=="jc"||x=="gT"||x=="gZ"||x=="aZ")return Article;
        if(x=="Fk"||x=="Fe")return For;
        if(x=="FeR")return FourOrFor;
        if(x=="F")return LeadingF;
        if(x=="cND"||x=="aND"||x=="jaN"||x=="jaND"||x=="SgN"||x=="N"||x=="fND")return Join;
        if(x=="tk"||x=="tkZ"||x=="tR"||x=="tRZ"||x=="tcR"||x=="tcRZ")return Hour;
        if(x=="MgN"||x=="MgNcT"||x=="MgNgT"||x=="MgNcTS"||x=="MgNgTS")return Minute;
        if(x=="SfKcND"||x=="SfKcNDS"||x=="SfKcNZ"||x=="SfKcNDZ"||x=="SfKcN"||x=="SfKcNDcNZ")return Second;
        if(x=="haF"||x=="hnF"||x=="ha")return Half;
        if(x=="KWeRTk"||x=="KWeRTkZ"||x=="KWeRdk")return Quarter;
        if(x=="cV"||x=="cF")return Of;
        if(x=="hcNDRcD"||x=="hcNDRgD")return Hundred;
        if(x=="vtZcND")return Thousand;
        if(x=="PLmZ")return Please;
    }
    auto match=[&](Name n){return x==(english?n.text:n.phones);};
    for(int i=0;i<20;i++)if(match(ones[i]))return i?i:Zero;
    for(int i=2;i<=9;i++)if(match(tens[i]))return i*10;
    return Other;
}

struct Sentence {
    int words[32]{},end=0,pos=0;
    int at(int delta=0)const{return pos+delta<end?words[pos+delta]:Other;}
    bool eat(int v){if(at()!=v)return false;++pos;return true;}
    static bool digit(int v){return v>=1&&v<=9;}
    int belowHundred(){
        const int n=at();
        if(n<1||n>=100)return 0;
        ++pos;
        if(n>=20&&n%10==0&&digit(at()))return n+words[pos++];
        return n;
    }
    int group(){
        int n=eat(Article)?1:belowHundred();
        if(digit(n)&&eat(Hundred)){
            n*=100;
            if(at()==Join && at(1)>0 && at(1)<100)++pos;
            n+=belowHundred();
        }
        return n;
    }
    int amount(){
        if(at()>=100&&at()<=limit+1)return words[pos++];
        int n=group();
        if(n>0&&n<=99&&eat(Thousand)){
            if(at()==Join&&at(1)>0&&at(1)<100)++pos;
            n=n*1000+group();
        }
        return n;
    }
    int fraction(){
        const int save=pos;
        eat(Article);
        if(eat(Half))return 2;
        if(eat(Quarter))return 1;
        if(eat(3)&&eat(Quarter))return 3;
        pos=save;return 0;
    }
    int unit(){
        if(eat(Hour))return 3600;
        if(eat(Minute))return 60;
        if(eat(Second))return 1;
        return 0;
    }
    int parse(){
        if(end && words[end-1]==Please)--end;
        eat(Please);
        const bool verb=eat(Set);
        if(at()==Article && at(1)==Article && at(2)==Timer)++pos;
        if(at()==Article && at(1)==Timer)++pos;
        const bool head=eat(Timer);
        if(head){
            if(pos==end)return ask;
            if(at()==Of&&at(1)==FourOrFor)++pos;
            if(at()==FourOrFor&&(at(1)==Second||at(1)==Minute||at(1)==Hour))words[pos]=4;
            if(!eat(For)&&!eat(FourOrFor)&&eat(Of)){
                if(at()==Article && (at(1)<100||at(1)==FourOrFor))++pos;
            }
            if(at()==Article&&at(1)<100)++pos;
            if(pos==end)return ask;
        }
        const bool tail=!head && pos<end && words[end-1]==Timer;
        if(tail)--end;
        const int failure=(head||verb||tail)?unclear:unknown;
        if(verb&&!head){
            if(!tail&&pos==end)return unknown;
            if(at()==Article && (at(1)<100||at(1)==LeadingF||at(1)==FourOrFor))++pos;
        }
        // "for" and "four" have identical pronunciations in some accents.
        for(int i=pos;i<end;++i)if(words[i]==FourOrFor)words[i]=4;
        if(at()==LeadingF && (at(1)==3||at(1)==13||at(1)==30))++pos;
        int total=0,previous=3601;
        while(pos<end){
            int part=fraction(),n=0;
            if(part){
                eat(Of);eat(Article);
            }else{
                n=amount();
                if(n==0)return failure;
                if(at()==Join){
                    ++pos;part=fraction();
                    if(!part)return failure;
                }
            }
            int scale=unit();
            if(!scale||scale>=previous)return failure;
            if(previous<3601 && n>=60)return failure;
            if(!part && at()==Join){
                const int save=pos++;
                part=fraction();
                if(!part || pos!=end){pos=save;part=0;}
            }
            if(part && (scale==1||pos!=end))return failure;
            if(n>limit/scale)return tooLong;
            total+=n*scale+part*scale/4;
            if(total>limit)return tooLong;
            previous=scale;
            if(eat(Join)&&pos==end)return failure;
        }
        return total?total:failure;
    }
};

inline int parse(const char *data,std::size_t capacity,bool english=false){
    if(!data||!capacity)return unknown;
    Sentence s;
    std::size_t pos=0;
    auto space=[&](char c){return c==' '||(english&&(c==','||c=='\t'||c=='\n'));};
    while(pos<capacity && data[pos]){
        if(space(data[pos])){++pos;continue;}
        // Only permit a hyphen inside a spelled-out phrase, never a minus sign.
        if(english&&data[pos]=='-'){
            if(!pos||pos+1>=capacity||data[pos-1]<'a'||data[pos-1]>'z'||
               data[pos+1]<'a'||data[pos+1]>'z')return unknown;
            ++pos;continue;
        }
        if(s.end==32)return unknown;
        const auto start=pos;
        bool digits=english&&data[pos]>='0'&&data[pos]<='9';
        while(pos<capacity&&data[pos]&&!space(data[pos])&&(!english||data[pos]!='-')){
            if(english&&digits!=(data[pos]>='0'&&data[pos]<='9'))break;
            ++pos;
        }
        if(pos==start)return unknown;
        const Token phoneme(data+start,pos-start);
        int token=identify(phoneme,english);
        if(!english){
            if(phoneme=="S"&&!s.end)continue;
            if(phoneme=="cV"&&s.end&&s.words[s.end-1]==Minute)token=Join;
            if(phoneme=="nR")token=s.end&&s.words[s.end-1]==Timer?Of:Set;
            if((phoneme=="gZ"||phoneme=="aZ")&&s.end==1&&s.words[0]==Article)s.words[0]=Set;
        }
        // A quick "timer for an hour" can join the two weak words.
        if(!english && phoneme=="cVcN"&&s.end&&s.words[s.end-1]==Timer){
            if(s.end>=31)return unknown;
            s.words[s.end++]=For;token=Article;
        }
        // "and" is often reduced to the same syllable as "an".
        if(!english && token==Article && s.end &&
           (s.words[s.end-1]==Hour||s.words[s.end-1]==Minute||
            (s.words[s.end-1]>0 && s.words[s.end-1]<100)) &&
           (phoneme=="cN"||phoneme=="aN"||phoneme=="gN"||phoneme=="jc"))token=Join;
        s.words[s.end++]=token;
    }
    if(pos==capacity||!s.end)return unknown;
    return s.parse();
}
inline int english(const char *data,std::size_t capacity){return parse(data,capacity,true);}
}
