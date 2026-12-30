#include "weather.hpp"
#include "cJSON.h"
#include <string>
#include <cstring>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <cassert>
using namespace sky;
static void checkFeeds(){
    constexpr int64_t epoch=1800000000;
    char url[96];int count=0;
    for(unsigned i=0;i<port::stationCount;++i){
        const char *address=port::stations[i].url;
        if(!songURL(i,url)){
            assert(!std::strstr(address,"somafm.com")&&!std::strstr(address,"radioparadise.com"));
            continue;
        }
        ++count;
        if(i==16){assert(!std::strcmp(url,"https://api.radioparadise.com/api/now_playing?chan=0"));continue;}
        std::string addr=address;
        const auto start=addr.rfind('/')+1;
        const auto slug=addr.substr(start,addr.find("-128-mp3")-start);
        assert("https://somafm.com/songs/"+slug+".json"==url);
    }
    assert(count==24&&!songURL(port::stationCount,url)&&!songURL(UINT32_MAX,url));
    const std::string soma=R"({"id":"groovesalad","songs":[{"date":"1799999900","title":"New &amp; Blue","artist":"North Ferry"},{"title":"Earlier"}]})";
    const std::string paradise=R"({"title":"After Dark","artist":"The Pines","other":[]})";
    port::Track t;
    auto parse=[&](unsigned id,const std::string &data,int64_t now=1800000000){
        return songInfo(id,data.data(),data.size(),now,t);
    };
    assert(parse(54,soma)&&!std::strcmp(t.title,"New & Blue")&&!std::strcmp(t.artist,"North Ferry"));
    assert(!parse(59,soma)&&!parse(54,soma,epoch+5301)&&!parse(54,soma,epoch-161));
    assert(parse(54,soma,epoch+5300)&&parse(54,soma,epoch-160));
    assert(!parse(3,soma)&&!parse(54,paradise)&&!parse(16,soma));
    for(size_t n=0;n<soma.size();++n)assert(!songInfo(54,soma.data(),n,epoch,t));
    assert(!parse(16,std::string(responseLimit+1,' '))&&!parse(16,paradise+"x"));
    assert(!parse(54,R"({"id":"groovesalad","songs":[]})"));
    assert(!parse(54,R"({"id":"groovesalad","songs":[{"title":"X","date":"17999999Z0"}]})"));
    assert(!parse(16,R"({"title":null,"artist":"A"})"));
    assert(parse(16,paradise)&&!std::strcmp(t.title,"After Dark")&&!std::strcmp(t.artist,"The Pines"));
    assert(parse(16,R"({"title":"Story Hour"})")&&!std::strcmp(t.title,"Story Hour")&&!t.artist[0]);
    assert(parse(16,R"({"title":"","artist":"ignored"})")&&!t.present());
    std::puts("PASS 24 station metadata feeds, correct ID, stale/future dates, truncation, show titles and clears.");
}
int main(int argc,char**argv){
    checkFeeds();
    assert(port::pacificOffset(1772963999)==-28800 && port::pacificOffset(1772964000)==-25200);
    assert(port::pacificOffset(1793523599)==-25200 && port::pacificOffset(1793523600)==-28800);
    assert(port::pacificOffset(1793523600-3600*24*13)==-25200);
    std::puts("PASS Palo Alto Pacific time at both 2026 DST changes without a forecast");
    char url[384]{},title[64]{};
    assert(!searchURL(url,sizeof url,""));
    assert(!searchURL(url,sizeof url,"2\r3"));
    assert(!searchURL(url,6,"Boston"));
    assert(searchURL(url,sizeof url,"New York &/#?"));
    assert(std::strstr(url,"New%20York%20%26%2F%23%3F&count=1"));
    Location p;
    auto find=[&](std::string s){return lookup(s.data(),s.size(),p,title);};
    assert(!find("null")&&!find("{}")&&!find("   ")&&!find(R"({"results":[{}]})"));
    assert(!find(R"({"results":[{"name":"A","longitude":-41,"latitude":91}]})"));
    assert(!find(std::string(responseLimit+1,' ')));
    assert(!find(std::string(200,'[')+std::string(200,']')));
    assert(find(R"({"results":[{"name":"Seattle","admin1":"Washington","country_code":"US","latitude":47.60621,"longitude":-122.33207}]})"));
    assert(std::strcmp(title,"Seattle, Washington, US")==0);
    assert(forecastURL(url,sizeof url,p));
    assert(std::strstr(url,"latitude=47.61&longitude=-122.33&"));
    assert(!std::strstr(url,"Seattle"));
    port::Weather out{};
    const int64_t now=1800000000;
    std::string f=R"({"current":{"time":1800000000,"temperature_2m":-3.6,"weather_code":73},"utc_offset_seconds":-28800,"daily":{"temperature_2m_max":[1],"temperature_2m_min":[-6]},"hourly":{"temperature_2m":[)";
    for(int i=0;i<48;i++)f+=(i?",":"")+std::to_string(i);
    f+=R"(],"weather_code":[)";
    for(int i=0;i<48;i++)f+=(i?",":"")+std::to_string(i%4);
    f+=R"(],"time":[)";
    for(int i=0;i<48;i++)f+=(i?",":"")+std::to_string(now+(i-23)*3600);
    f+="]}}";
    assert(forecast(f.data(),f.size(),now,p,out));
    assert(out.ready&&out.temp==-4&&out.code==73&&out.hi==1&&out.lo==-6&&out.upcoming[3]==35);
    assert(out.hours[0]==int((now/3600+3-8)%24));
    assert(!forecast(f.data(),f.size(),now+7200,p,out));
    for(size_t i=0;i<f.size();i++)assert(!forecast(f.data(),i,now,p,out));
    for(auto bad:{"null","112","{}","3.45","true","1e500"}){
        std::string s=f;s.replace(s.find("73}"),2,bad);
        assert(!forecast(s.data(),s.size(),now,p,out));
        assert(out.temp==-4);
    }
    std::puts("PASS weather validation, URL escaping, truncated responses, stale forecasts, midnight crossing");
    if(argc==3){
        auto get=[](const char *path){
            std::ifstream src(path);assert(src);
            return std::string((std::istreambuf_iterator<char>(src)),std::istreambuf_iterator<char>());
        };
        assert(find(get(argv[1])));
        auto data=get(argv[2]);
        auto root=cJSON_Parse(data.c_str());
        assert(root);
        auto t=cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(root,"current"),"time");
        assert(cJSON_IsNumber(t));
        assert(forecast(data.data(),data.size(),int64_t(t->valuedouble),p,out));
        cJSON_Delete(root);
        std::puts("PASS real Open-Meteo example for location, time zone, current, daily and hourly forecasts");
    }
}
