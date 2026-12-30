// Synthetic observations only. Capture here means the model's output
// when fed compressed computer voices. No recordings or microphone input.
#include "shortcuts.hpp"
#include "mixer.hpp"
#include "phrases.hpp"
#include <vector>
#include <cstdio>
#include <fstream>
#include <string>
#include <cassert>
using namespace port;
using C=Command;
int main(int argc,char**argv){
    using namespace willow;
    struct Log {int n,expected,first,graph;const char *raw;};
    const Log cases[]={
        {55,-24,222,0," BRm Wgj Mm"},
        {56,-26,26,0," TiMk"},
        {57,-220,29,0,""},
        {58,-24,24,0," BRm"},
        {59,-29,29,0," STcB"},
        {60,-221,29,0," ST"},
        {61,-26,26,0," SfD c TiMk"},
        {62,-7,29,0," KaNScL"},
        {63,-7,29,0,""},
        {64,-12,12,0," PLd RdNZ"},
        {65,-24,29,0," STnRT BRm"},
        {66,-220,29,0," STnP"},
        {67,-26,26,0," SfT"},
        {68,-26,27,0,"nR TiM"},
        {69,-5,5,0," KnZ"},
        {70,-6,222,0," RgZoM"},
        {71,-12,12,0," Rd"},
        {72,-29,29,0," KaNS"},
        {93,-24,222,0," BRmD Wgj Mm"},
        {94,-24,222,0," BRmZjk"},
        {96,-220,29,0," ST"},
        {97,-26,26,0,"i"},
        {6,150,1150,30," To MgNcTS cND vkDm SfKcNDZ"},
        {4,150,1150,0," SfT c TiMk FeR To MgNcTS cND vkDm SfKcNDZ"},
        {0,420,1420,0," SfVcN MgNcTS"},
        {1,90,27,0," S SfD c TiMk FeR NiNm SfKcNDZ"},
        {3,420,27,0," jc gZ SfVcN MgNcT TiMk"},
        {5,-26,26,0,"fT c TiMk"},
        {27,30,1030,30," vkDm SfKcNDZ"},
        {28,14400,15400,14400," FeR tk"},
        {20,30,1030,30," SfT c vkDm SfKcND TiM"},
        {86,20,1020,0," SfD c TiMk FeR TWfNTm SfKcNDZ"},
        {99,600,27,0," SfT c TiM cV cTfND"},
        {100,1500,2500,0," TWfNTm FiV MgNcTS"},
        {98,4500,5500,0," WcN tk cND FgFmN MgNcT"},
        {26,420,27,0," SfD c TiM nR FeR SfVcN MgNcTS"},
        {23,90,27,0," WcN MgN cV vkm SfKcNDZ"},
        {18,1800,2800,0," jc c TiMk FeR haF aN tk"},
        {82,14,1014,14," FeRTmN"},
        {83,2220,3220,0," vkDm SfcN MgNcTS"},
        {84,375,27,0," SgKS MgNcTS SgN FgFTmN SfKcNDZ"},
        {88,150,1150,0," To MgNcTS cND vkDm SfKcNDZ"},
        {89,1140,27,0," NiNmN MgNcTS"},
        {90,420,27,0," STnRT aZ SfVcN MgNcT TiMk"},
        {92,-2,2,0," WcT fS jc"},
        {76,0,222,0," Mi NdM gZ DaNcL"},
        {77,0,222,0," RmD c BwK"},
        {78,0,1007,7," SaVcN"},
        {15,3600,4600,0," WcN tk"},
    };
    int correct=0,retries=0,wrong=0;
    std::ifstream bundled("tests/synthetic-commands.ima",std::ios::binary);
    assert(argc>1||bundled);
    for(auto &v:cases){
        Intent intent;Shortcuts extras;
        int first=0,last=0,energy=0;
        {
            std::vector<int16_t> speech(160*43);
            if(argc>1){
            char path[700];std::snprintf(path,sizeof path,"%s/%02d-0.pcm",argv[1],v.n);
            std::ifstream in(path,std::ios::binary);assert(in);
            while(in){int16_t s;in.read(reinterpret_cast<char*>(&s),2);if(in)speech.push_back(s);}
            }else{
                uint32_t id,n;
                bundled.read(reinterpret_cast<char*>(&id),4);bundled.read(reinterpret_cast<char*>(&n),4);
                assert(bundled&&id==uint32_t(v.n)&&n&&n<65536);
                std::vector<uint8_t> compressed(n);
                bundled.read(reinterpret_cast<char*>(compressed.data()),n);
                assert(bundled);
                Ima ima;
                for(unsigned k=0;k<2*n;++k)speech.push_back(ima.read(compressed.data(),k));
            }
            speech.resize(speech.size()+16000);
            for(int i=0;i+512<int(speech.size());i+=512){
                auto *a=speech.data()+i;extras.observe(a,512,i+512);
                int avg=0,peak=0;for(int j=0;j<512;++j){int val=abs(a[j]);avg+=val;peak=max(peak,val);}
                avg/=512;energy=max(energy,avg);
                if(peak>=650&&avg>max(62,energy/7)){last=i+512;if(!first)first=last;}
            }
        }
        if(v.first>0&&v.first<1000&&v.first!=int(C::Missed)&&v.first!=int(C::RetryDuration))intent.fixed=C(v.first);
        intent.time.observe(v.raw,256,0);intent.time.match=v.graph;
        auto hit=intent.heard(true,first,last);
        C refined=extras.refine(hit,v.raw,last);
        int n=requestedSeconds(refined);if(!n&&refined!=C::Missed)n=-int(refined);
        if(n==v.expected || (n==-27&&v.expected==0))correct++;
        else if(n==0||n==-27)retries++;
        else wrong++;
        if(argc>1 && (n!=v.expected||hit!=refined))
            std::printf("%d before %d now %d expected %d strength %d best %d delta %d span %d\n",v.n,int(hit),n,v.expected,extras.nearest.best,int(extras.nearest.answer),extras.nearest.second-extras.nearest.best,(last-first)/16);
    }
    std::printf("Synthetic line replay %d correct %d retry %d wrong\n",correct,retries,wrong);
    assert(correct>=48 && wrong==0);
}
