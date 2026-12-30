#include "world.hpp"
#include "pose.hpp"
#include "atlas.hpp"
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>
#include <cmath>
#include <cstring>
using namespace port;
using S=Story;
using A=Action;
namespace {
static World w;
static Color pixels[framePixels]{};
static std::vector<uint8_t> atlasBytes(atlas::bytes);
static uint32_t visual(){
    uint32_t hash=2166136261u;
    for(int y=0;y<240;y+=3)for(int x=0;x<247;x+=3)
        hash=(hash^pixels[y*width+x])*16777619u;
    return hash;
}
void show(int ms=0){
    w.advance(w.now+ms);
    paint(w,atlasBytes.data(),pixels);
}
void reset(){
    w=World{};w.hw.touch=w.hw.codec=w.hw.store=true;
    w.pal.begin(S::Rest,0);show();
}
void tap(int x,int y,int ms=95){
    w.touch(true,x,y);show(ms);w.touch(false,x,y);show(30);
    assert(w.page==Page::Home&&!w.pal.holding()&&!w.down&&!w.voice);
}
void shuffled(){
    // 1000 seeds, 100 different cycles each. Include zero and test
    // across the 32-bit millisecond boundary.
    unsigned first=0,transitions=0;
    std::set<unsigned long long> perms;
    for(uint32_t seed=0;seed<1000;seed++){
        Companion c;c.seed(seed*924819u);int64_t now=(1LL<<32)-97;
        S last=S::Hello;
        for(int round=0;round<100;++round){
            unsigned seen=0;
            unsigned long long code=0;
            for(int j=0;j<10;++j){
                c.step(now);assert(c.scene==S::Rest);
                assert(c.length>=1640 && c.length<=6289);
                now+=c.length;
                c.step(now);
                assert(c.scene!=last);
                assert(c.scene>=S::Drift&&c.scene<=S::Pilot);
                unsigned bit=1u<<(int(c.scene)-1);assert(!(bit&seen));seen|=bit;
                if(!round&&!j)first|=bit;
                last=c.scene;now+=c.length;transitions++;
                code=(code<<4)|int(c.scene);
            }
            assert(seen==1023);
            if(!round)perms.insert(code);
        }
    }
    assert(perms.size()>=980 && first==1023);
    std::printf("PASS %u random events, all ten sketches per shuffle, %zu distinct opening orders, no adjacent repeats\n",transitions,perms.size());
}
void gestures(){
    reset();auto &c=w.pal;
    tap(c.noseX,c.noseY);assert(c.scene==S::Boop&&!w.phrase.used);
    reset();tap(c.pinX,c.pinY);assert(c.scene==S::Drift);
    for(int i=0;i<70;i++){
        auto last=c.scene;
        tap(c.pinX,c.pinY);
        assert(c.scene>=S::Drift&&c.scene<=S::Pilot&&c.scene!=last);
    }
    reset();tap(c.handX[0],c.handY[0]);assert(c.scene==S::Five&&c.side==-1);
    reset();tap(c.handX[1],c.handY[1]);assert(c.scene==S::Five&&c.side==1);
    reset();tap(90,129);assert(c.scene==S::Glance && w.phrase.used==1);
    reset();tap(90,129,780);assert(c.scene==S::Cuddle);
    tap(87,148);assert(c.scene==S::Rise);
    reset();w.touch(true,142,65);show(58);
    for(int i=0;i<55;i++){w.touch(true,98+i*2,73+i%8);show(18);}
    w.touch(false,206,78);assert(c.scene==S::Pet&&!w.phrase.used);
    reset();w.touch(true,171,211);show(45);w.touch(true,163,96);show(27);w.touch(false,163,96);
    assert(c.scene==S::Toss);
    reset();w.touch(true,126,68);show(900);w.touch(true,397,284);show(105);
    w.touch(false,397,284);assert(w.page==Page::Home);
    reset();w.touch(true,123,66);show(330);w.cancelTouch();
    assert(!w.down&&!c.holding()&&w.request==Request::None);
    w.startTimer(5);w.change(Page::Home);show();
    w.touch(true,91,126);show(5500);assert(w.page==Page::Finished&&!c.holding());
    w.touch(false,324,273);assert(w.page==Page::Finished);
    reset();w.voice=true;w.touch(true,77,123);w.touch(false,77,123);assert(w.request==Request::VoiceOnce);
    std::puts("PASS paw, cheek, star, boop, rub, cuddle, wake, throw, cancel, timer interruption and voice shortcut");
}
void everyFrame(){
    reset();
    unsigned total=0;
    for(int i=0;i<=int(S::Bed);i++){
        auto s=Story(i);
        int duration=Companion::duration(s);
        w=World{};w.hw.touch=w.hw.codec=w.hw.store=true;
        if(s==S::Win)w.page=Page::Finished;
        if(s==S::Bed)w.page=Page::Night;
        if(s==S::Speak)w.hw.playing=true;
        if(s==S::Listen)w.hw.mic=Mic::Listening;
        w.pal.begin(s,0);
        std::set<uint32_t> hashes;
        for(int t=0;t<duration;t+=50){
            w.now=t;paint(w,atlasBytes.data(),pixels);hashes.insert(visual());total++;
            if(w.page!=Page::Home)continue;
            assert(w.hit(w.pal.noseX,w.pal.noseY)==A::Willow);
            assert(w.hit(w.pal.pinX,w.pal.pinY)==A::Willow);
            assert(w.hit(36,25)==A::Settings);
            assert(w.hit(306,276)==A::Games);
            assert(w.request==Request::None && w.phrase.used==0&&!w.voice);
        }
        assert(hashes.size()>=15);
    }
    std::printf("PASS %u frames across all %d idle, gesture, speaking, listening, timer and bedside poses\n",total,int(S::Bed)+1);
}
}
int main(){
    FILE* f=std::fopen("main/art.bin","rb");assert(f);
    assert(std::fread(atlasBytes.data(),1,atlasBytes.size(),f)==atlasBytes.size());std::fclose(f);
    shuffled();gestures();everyFrame();
}
