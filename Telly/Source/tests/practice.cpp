// Exercise the on-device personal matcher with held-out synthetic phrases.
// Input is rendered speech only. No microphone, account or network access.
#include "wake_pattern.hpp"
#include "mixer.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <vector>
using namespace telly;

struct Scene {const char* label;int divide,noise,echo;};
static const Scene room[]={{"quiet",2,9,0},{"quieter + reflections",6,16,1},{"soft + noise",8,45,1}};
static Pattern render(const char* directory,int voice,int phrase,Scene scene){
    char name[32];std::snprintf(name,sizeof name,"/%d-%02d.pcm",voice,phrase);
    std::ifstream stream(std::string(directory)+name,std::ios::binary);assert(stream);
    std::vector<int16_t> data(16000*5);
    // 0.4 seconds to settle, up to three seconds of synthetic speech.
    stream.read(reinterpret_cast<char*>(data.data()+6400),3*16000*2);
    assert(stream.gcount()>600);
    std::mt19937 rng(1327+voice*271+phrase*73);
    Extractor detector;Pattern candidate{};
    willow::InputFilter codec;
    int16_t frame[320]{},mono[160]{};
    for(int t=0;t<int(data.size());t+=160){
        for(int i=0;i<160;++i){
            int k=t+i,v=data[k];
            if(scene.echo && k>=688)v+=data[k-304]/6+data[k-688]/11;
            v=v/scene.divide+int(rng()%(2*scene.noise+1))-scene.noise;
            frame[2*i+voice%2]=int16_t(bound(v,-32767,32767));
        }
        codec.convert(frame,mono);
        if(detector.push(mono,candidate))return candidate;
    }
    return Pattern{};
}
int main(int argc,char**argv){
    assert(argc==2);
    const char *names[]={"Normal","High","Max"};
    for(int group=0;group<2;++group){
        const int first=group?22:0;Profile learned[5]{};
        for(int v=0;v<5;++v){
            learned[v]={Profile::code,{render(argv[1],v,first,room[0]),render(argv[1],v,first+1,room[0])}};
            assert(learned[v].valid()&&distance(learned[v].take[0],learned[v].take[1])<=405);
        }
        std::printf("Personal %s Telly. Five of five synthetic voices enrolled in two takes.\n",group?"Hey":"Hi");
        for(auto &scene:room){
            int accepted[3]{},wrong[3]{},spurious[3]{};
            for(int v=0;v<5;++v){
                for(int k=0;k<19;++k){
                    int line=k<2?(group?(k?24:4):k+2):k+3;
                    auto test=render(argv[1],v,line,scene);
                    for(int level=0;level<3;++level)if(match(learned[v],test,level)){
                        if(k<2)++accepted[level];
                        else{
                            ++wrong[level];if(line!=6)++spurious[level];
                        }
                    }
                }
            }
            for(int level=0;level<3;++level){
                std::printf("  %-21s %-6s  matched %2d/10, other phrases %d/85 (%d like Bye Teddy)\n",
                            scene.label,names[level],accepted[level],wrong[level],wrong[level]-spurious[level]);
            }
        }
    }
}
