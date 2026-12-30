#pragma once
#include "world.hpp"
namespace sky {
constexpr size_t responseLimit=12288;
struct Location {
    int32_t latE4=0,lonE4=0;
    char name[42]{};
    bool valid()const;
};
int stanfordOffset(int64_t epoch);
bool searchURL(char *url,size_t n,const char *name);
bool forecastURL(char *url,size_t n,const Location &place);
bool songURL(unsigned id,char (&url)[96]);
bool songInfo(unsigned id,const char *json,size_t bytes,int64_t now,port::Track &out);
bool lookup(const char *json,size_t bytes,Location &out,char (&label)[64]);
bool forecast(const char *json,size_t bytes,int64_t now,const Location &place,port::Weather &out);
}
