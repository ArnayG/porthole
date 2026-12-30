// Compare board startup to the animated renderer, sampled at 1 ms increments.
#include "atlas.hpp"
#include "slide.hpp"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <cstdlib>
#include <zlib.h>
using namespace port;
static Color a[framePixels],b[framePixels];
int main(int argc,char **argv){
    assert(argc==3);
    std::vector<uint8_t> art(atlas::bytes);
    auto f=std::fopen("main/art.bin","rb");
    assert(f&&std::fread(art.data(),1,art.size(),f)==art.size());std::fclose(f);
    unsigned wanted=unsigned(std::strtoul(argv[1],nullptr,16));
    int found=0;
    for(int time=0;time<=10;++time){
        auto *front=a,*back=b;
        World boot;boot.hw.touch=boot.hw.store=boot.hw.codec=true;
        boot.pal.seed(42);boot.giftQueued=true;boot.now=766;boot.welcome();boot.advance(boot.now+time);
        Pages start;
        assert(start.render(boot,art.data(),front,back)&&!start.active());
        unsigned c=crc32(0,reinterpret_cast<const Bytef*>(front),sizeof a);
        if(c==wanted){
            std::printf("First frame CRC %08x at %d ms after starting the welcome scene\n",c,time);
            if(found++==0){
                auto *out=std::fopen(argv[2],"wb");assert(out);
                assert(std::fwrite(front,sizeof a,1,out)==1);std::fclose(out);
            }
        }
    }
    return found?0:1;
}
