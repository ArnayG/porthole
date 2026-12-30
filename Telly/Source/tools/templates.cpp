// Extract the same compact spectral features used by the TV.
// Run after tools/shortcuts.py. The order of the phrases must agree.
#include "wake_pattern.hpp"
#include <cstdio>
#include <vector>
#include <string>
#include <fstream>
#include <cassert>
using namespace telly;
Pattern pattern(const std::string &name){
    std::ifstream f(name,std::ios::binary);assert(f);
    std::vector<int16_t> data(160*40);
    while(f){int16_t s;f.read(reinterpret_cast<char*>(&s),2);if(f)data.push_back(s);}
    data.resize(data.size()+8000);
    Extractor ex;Pattern p{},result{};
    for(int i=0;i+160<=(int)data.size();i+=160)
        if(ex.push(data.data()+i,p)&&p.duration>result.duration)result=p;
    return result;
}
struct Spec {int id; Pattern t;};
int main(int argc,char**argv){
    assert(argc==3);
    int ids[]={24,24,24,26,26,26,29,29,220,220,7,7,7,221,12,12,5,6};
    auto get=[&](int i,int j){
        char file[32];std::snprintf(file,sizeof file,"/%02d-%02d.pcm",i,j);
        return pattern(std::string(argv[1])+file);
    };
    std::vector<Spec> set;
    for(int i=0;i<18;i++)for(int j=0;j<6;j++){
        auto a=get(i,j);if(a.valid())set.push_back({ids[i],a});
    }
    assert(set.size()==108);
    FILE *out=std::fopen(argv[2],"w");assert(out);
    std::fprintf(out,"// Synthetic short-command references. No user microphone input.\n");
    for(auto &s:set){
        std::fprintf(out,"    {%d,{%d,{\n",s.id,s.t.duration);
        for(auto& f:s.t.frames){
            std::fprintf(out,"        {{");
            for(int v:f.v)std::fprintf(out,"%d,",v);
            std::fprintf(out,"}},\n");
        }
        std::fprintf(out,"    }}},\n");
    }
    std::fclose(out);
}
