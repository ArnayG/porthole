#include "weather.hpp"
#include "cJSON.h"
#include <cmath>
#include <ctime>
#include <cstdio>
#include <cstring>

namespace sky {
namespace {
using Node=const cJSON*;
// The API returns shallow, finite objects. Reject unexpected lengths and
// excessive nesting before invoking a recursive decoder on an embedded stack.
struct Response {
    cJSON *root=nullptr;
    Response(const char *bytes,size_t n){
        if(!bytes || !n || n>responseLimit)return;
        bool quoted=false,escaped=false;
        int depth=0;
        for(size_t i=0;i<n;i++){
            const char c=bytes[i];
            if(!c)return;
            if(escaped){escaped=false;continue;}
            if(c=='\\' && quoted){escaped=true;continue;}
            if(c=='"'){quoted=!quoted;continue;}
            if(!quoted){
                if((c=='{' || c=='[') && ++depth>10)return;
                if((c=='}' || c==']') && --depth<0)return;
            }
        }
        if(quoted||depth)return;
        const char *at=nullptr;
        root=cJSON_ParseWithLengthOpts(bytes,n,&at,0);
        if(!root)return;
        while(at<bytes+n && (*at=='\n'||*at==' '||*at=='\r'||*at=='\t'))at++;
        if(at!=bytes+n||!cJSON_IsObject(root)){cJSON_Delete(root);root=nullptr;}
    }
    ~Response(){cJSON_Delete(root);}
};
Node item(Node root,const char *key){return cJSON_GetObjectItemCaseSensitive(root,key);}
Node index(Node array,int i){return cJSON_IsArray(array)?cJSON_GetArrayItem(array,i):nullptr;}
bool value(Node v,double lo,double hi){
    return cJSON_IsNumber(v) && std::isfinite(v->valuedouble) && v->valuedouble>=lo && v->valuedouble<=hi;
}
bool integer(Node v,int lo,int hi,int &dst){
    if(!value(v,lo,hi))return false;
    dst=int(std::lround(v->valuedouble));return true;
}
bool temp(Node v,int &dst){return integer(v,-110,75,dst);}
bool code(Node v,int &dst){return integer(v,0,99,dst) && dst==v->valuedouble;}
void ascii(char *dst,size_t cap,Node v){
    size_t out=0;
    if(const char *s=cJSON_GetStringValue(v))for(;*s && out+1<cap;s++){
        const unsigned c=uint8_t(*s);
        if(c>=32 && c<=126)dst[out++]=char(c);
        else if(c>=192)dst[out++]='?';
    }
    dst[out]=0;
}
}
// Pacific time for the fixed Stanford, CA preset, even when only NTP
// is reachable. The US transitions are at 10:00 and 09:00 UTC.
int stanfordOffset(int64_t epoch){
    const std::time_t t=std::time_t(epoch);
    std::tm stamp{};
    if(!gmtime_r(&t,&stamp))return -28800;
    const int month=stamp.tm_mon+1;
    if(month<3 || month>11)return -28800;
    if(month>3 && month<11)return -25200;
    const int first=1+(stamp.tm_mday-1-stamp.tm_wday+7)%7;
    const int transition=first+(month==3?7:0);
    const bool after=stamp.tm_mday>transition ||
        (stamp.tm_mday==transition && stamp.tm_hour>=(month==3?10:9));
    return after==(month==3)?-25200:-28800;
}
bool Location::valid()const{
    if(!name[0] || name[sizeof(name)-1] || latE4 < -900000 || latE4 > 900000 ||
        lonE4 < -1800000 || lonE4 > 1800000)return false;
    for(auto c:name){if(!c)break;if(uint8_t(c)<32||uint8_t(c)>126)return false;}
    return true;
}
bool searchURL(char *url,size_t n,const char *name){
    if(!name||std::strlen(name)<3||std::strlen(name)>40)return false;
    char encoded[121]{};size_t at=0;const char hex[]="0123456789ABCDEF";
    for(;*name;name++){
        unsigned c=uint8_t(*name);
        if(c<32||c>126)return false;
        if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='.'||c=='_')encoded[at++]=char(c);
        else{encoded[at++]='%';encoded[at++]=hex[c>>4];encoded[at++]=hex[c&15];}
    }
    int len=std::snprintf(url,n,"https://geocoding-api.open-meteo.com/v1/search?name=%s&count=1&language=en&format=json",encoded);
    return len>0 && size_t(len)<n;
}
bool forecastURL(char *url,size_t n,const Location &p){
    if(!p.valid())return false;
    // Only city-scale coordinates are sent. No identifiers or device data.
    int len=std::snprintf(url,n,"https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
        "&current=temperature_2m,weather_code&hourly=temperature_2m,weather_code"
        "&daily=temperature_2m_max,temperature_2m_min&forecast_days=2&timezone=auto&timeformat=unixtime",
        p.latE4/10000.0,p.lonE4/10000.0);
    return len>0 && size_t(len)<n;
}
// A fallback for two broadcasters which expose a separate current-song
// feed. The URL comes only from the compiled station list. No arbitrary
// metadata, passwords or user identifiers can enter the outgoing request.
static const char *somaId(unsigned id){
    if(id>=port::stationCount)return nullptr;
    const char *url=port::stations[id].url;
    constexpr auto prefix="https://ice5.somafm.com/";
    size_t length=std::strlen(prefix);
    return std::strncmp(url,prefix,length)?nullptr:url+length;
}
bool songURL(unsigned id,char (&url)[96]){
    if(id>=port::stationCount)return false;
    if(!std::strcmp(port::stations[id].url,"https://stream.radioparadise.com/mp3-128")){
        std::strcpy(url,"https://api.radioparadise.com/api/now_playing?chan=0");
        return true;
    }
    const char *slug=somaId(id);
    if(!slug)return false;
    int n=0;
    while((slug[n]>='a'&&slug[n]<='z')||(slug[n]>='0'&&slug[n]<='9'))++n;
    if(n<1||n>36||std::strcmp(slug+n,"-128-mp3"))return false;
    std::snprintf(url,sizeof url,"https://somafm.com/songs/%.*s.json",n,slug);
    return true;
}
bool songInfo(unsigned id,const char *json,size_t bytes,int64_t now,port::Track &out){
    char url[96];
    if(!songURL(id,url))return false;
    Response r(json,bytes);
    if(!r.root)return false;
    Node entry=r.root;
    if(const auto *slug=somaId(id)){
        auto name=cJSON_GetStringValue(item(r.root,"id"));
        size_t expected=std::strcspn(slug,"-");
        if(!name||std::strlen(name)!=expected||std::strncmp(name,slug,expected))return false;
        const auto *first=index(item(r.root,"songs"),0);
        if(!first)return false;
        auto date=cJSON_GetStringValue(item(first,"date"));
        if(!date||std::strlen(date)!=10)return false;
        int64_t when=0;
        for(;*date;date++){
            if(*date<'0'||*date>'9')return false;
            when=when*10+*date-'0';
        }
        // Allow long ambient sets but don't revive a stale playlist.
        if(when>now+60||now-when>5400)return false;
        entry=first;
    }
    const auto *song=cJSON_GetStringValue(item(entry,"title"));
    if(!song)return false;
    port::titles::fields(song,cJSON_GetStringValue(item(entry,"artist")),out);
    return true;
}
bool lookup(const char *json,size_t bytes,Location &out,char (&label)[64]){
    Response r(json,bytes);
    const auto result=index(item(r.root,"results"),0);
    auto lat=item(result,"latitude"),lon=item(result,"longitude");
    if(!value(lat,-90,90)||!value(lon,-180,180))return false;
    Location candidate{};
    candidate.latE4=int(std::lround(lat->valuedouble*10000));
    candidate.lonE4=int(std::lround(lon->valuedouble*10000));
    char region[24]{},country[4]{};
    ascii(candidate.name,sizeof(candidate.name),item(result,"name"));
    ascii(region,sizeof(region),item(result,"admin1"));
    ascii(country,sizeof(country),item(result,"country_code"));
    if(!candidate.valid())return false;
    std::snprintf(label,sizeof(label),"%.32s%s%.21s%s%.3s",candidate.name,
        region[0]?", ":"",region,country[0]?", ":"",country);
    out=candidate;
    return true;
}
bool forecast(const char *json,size_t bytes,int64_t now,const Location &place,port::Weather &out){
    if(!place.valid()||now<1700000000)return false;
    Response r(json,bytes);
    Node root=r.root,cur=item(root,"current"),day=item(root,"daily"),hours=item(root,"hourly");
    auto utc=item(cur,"time");
    if(!value(utc,double(now-5400),double(now+900)))return false;
    port::Weather t{};
    if(!integer(item(root,"utc_offset_seconds"),-43200,50400,t.offsetSeconds)||
       !temp(item(cur,"temperature_2m"),t.temp)||!code(item(cur,"weather_code"),t.code)||
       !temp(index(item(day,"temperature_2m_max"),0),t.hi)||
       !temp(index(item(day,"temperature_2m_min"),0),t.lo)||t.hi<t.lo)return false;
    Node times=item(hours,"time");
    const int n=cJSON_GetArraySize(times);
    if(!cJSON_IsArray(times)||n<13||n>72)return false;
    int base=-1;
    int64_t previous=0;
    for(int i=0;i<n;i++){
        Node stamp=index(times,i);
        if(!value(stamp,double(now-108000),double(now+216000)))return false;
        const int64_t at=int64_t(stamp->valuedouble);
        if(i && at-previous!=3600)return false;
        if(at<=now)base=i;
        previous=at;
    }
    if(base<0||base+12>=n)return false;
    for(int i=0;i<4;i++){
        int j=base+(i+1)*3;
        t.hours[i]=int((int64_t(index(times,j)->valuedouble)+t.offsetSeconds)/3600%24);
        if(!temp(index(item(hours,"temperature_2m"),j),t.upcoming[i])||
           !code(index(item(hours,"weather_code"),j),t.codes[i]))return false;
    }
    std::memcpy(t.place,place.name,sizeof t.place);
    t.sampled=now;t.ready=t.havePlace=true;
    out=t;
    return true;
}
}
