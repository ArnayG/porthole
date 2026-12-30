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
                assert(c.length>=5000 && c.length<=7000);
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
void cadence(){
    reset();w.pal.seed(776u);
    w.change(Page::Settings);show(100);w.change(Page::Home);show();
    assert(w.pal.scene==S::Rest);
    for(int i=0;i<100000;i++){
        const auto start=w.pal.began;
        w.advance(start+4999);
        assert(w.pal.scene==S::Rest && w.pal.length>=5000&&w.pal.length<=7000);
        w.advance(start+w.pal.length);
        assert(w.pal.scene>=S::Drift&&w.pal.scene<=S::Pilot);
        w.advance(w.now+w.pal.length);
        assert(w.pal.scene==S::Rest);
        assert(!w.voice&&w.page==Page::Home&&!w.phrase.used&&w.request==Request::None);
    }
    w.hw.playing=true;w.hw.speech=90;show();
    assert(w.hw.talking());show(11500);
    w.hw.playing=false;w.hw.speech=-1;show();
    show(4999);assert(w.pal.scene==S::Rest);
    tap(w.pal.pinX,w.pal.pinY);assert(w.pal.scene!=S::Rest);
    std::puts("PASS 100000 uninterrupted 5 to 7 second rests, no accidental microphone activation and no sound requests");
}
void training(){
    reset();
    const auto click=[](A a){
        show(55);
        for(int i=0;i<w.targets;i++)if(w.buttons[i].action==a){
            auto b=w.buttons[i];
            int x=b.x+b.w/2,y=b.y+b.h/2;
            assert(w.hit(x,y)==a);
            w.touch(true,x,y);show(80);w.touch(false,x,y);show(66);return;
        }
        std::fprintf(stderr,"Missing action %d on page %d\n",int(a),int(w.page));assert(false);
    };
    click(A::Voice);assert(!w.voice);click(A::Enable);
    assert(w.voice&&w.sensitivity==1);w.hw.mic=Mic::Waiting;
    for(int i=0;i<3;i++){click(A::Sense);assert(w.sensitivity==(i+2)%3);}
    click(A::Teach);assert(w.page==Page::Teach&&w.lesson==Lesson::None);
    click(A::TryWake);show(5750);assert(w.lesson==Lesson::None&&!w.hw.learned);
    click(A::Take);assert(w.lesson==Lesson::First);click(A::CancelWake);
    w.finishLesson(Answer::Good);assert(w.takes==0);
    click(A::Take);w.finishLesson(Answer::Good);assert(w.takes==1);
    click(A::Take);w.finishLesson(Answer::Different);assert(w.takes==1);
    click(A::Take);w.finishLesson(Answer::Good);assert(w.takes==2&&!w.hw.learned);
    click(A::TryWake);w.finishLesson(Answer::Personal);assert(!w.hw.learned);
    w.command(Command::Rain);assert(!w.rainEnd&&w.page==Page::Teach);
    click(A::KeepWake);w.finishLesson(Answer::Good);assert(w.hw.learned);
    click(A::ForgetWake);assert(w.hw.learned&&w.eraseQuestion);
    click(A::CancelWake);assert(w.hw.learned&&!w.eraseQuestion);
    click(A::ForgetWake);click(A::ForgetWake);w.finishLesson(Answer::Good);assert(!w.hw.learned);
    click(A::Take);w.deadline=w.now+300;show(420);
    assert(w.page==Page::Finished&&w.lesson==Lesson::None);
    w.phrase={};click(A::Done);click(A::Voice);click(A::Teach);
    click(A::Take);w.voice=false;show(70);
    assert(w.page==Page::Voice&&w.lesson==Lesson::None&&!w.takes);
    std::puts("PASS wake setup, adjustable sensitivity, failed take, timeout, practice, consent, deletion, mute and cancellation");
}
void speaking(){
    reset();
    for(int k=0;k<=int(Page::Breathe);++k){
        w=World{};w.hw.codec=w.hw.touch=w.hw.store=true;
        w.voice=k==int(Page::Teach);w.page=Page(k);
        w.hw.playing=true;w.hw.speech=0;
        w.now=738;
        paint(w,atlasBytes.data(),pixels);std::vector<Color> old(pixels,pixels+framePixels);
        w.hw.speech=100;paint(w,atlasBytes.data(),pixels);
        int n=0;for(int i=0;i<framePixels;i++)n+=pixels[i]!=old[i];
        if(n<10)std::fprintf(stderr,"Page %d has no speech movement\n",k);
        assert(n>=10);
        w.nextPaint=0;w.dirty=false;w.advance(900);
        assert(w.dirty&&w.nextPaint-w.now<=60);
    }
    std::puts("PASS every screen animates during replies and responds to changes in speech level");
}
// Check both halves of the silhouette in the actual RGB565 output.
// The paw is bright. The patch just above it shows scarf and shaded fur.
void steadyPaws(){
    reset();
    auto planted=[](){
        auto light=[](int x,int top){
            int fur=0;
            for(int y=top;y<top+8;++y)for(int i=x-8;i<x+8;++i){
                const auto c=pixels[y*width+i];
                if((c>>11)>=28 && ((c>>5)&63)>=51)++fur;
            }
            return fur;
        };
        for(int x:{78,180}){
            assert(light(x,185)<64);
            assert(light(x,205)>=120);
        }
        assert(w.pal.handX[0]==84 && w.pal.handX[1]==174);
        assert(w.pal.handY[0]==215 && w.pal.handY[1]==215);
    };
    for(int i=0;i<920;i++){
        w.now=50LL*i;
        w.hw.playing=(i%160)>=60;
        w.hw.speech=w.hw.playing?(i*61)%101:-1;
        paint(w,atlasBytes.data(),pixels);
        planted();
    }
    // A wave or a listening paw returns smoothly, even when a reply
    // starts between frames. A page change cannot replay stale hand poses.
    for(auto s:{S::Hello,S::Listen}){
        reset();w.pawTransition.sampled=-1;w.pal.begin(s,0);w.now=300;
        if(s==S::Listen)w.hw.mic=Mic::Listening;
        paint(w,atlasBytes.data(),pixels);
        int y=w.pal.handY[1];
        assert(y<180);
        w.hw.mic=Mic::Waiting;w.hw.speech=85;w.hw.playing=true;
        for(int i=0;i<=6;i++){
            show(50);
            int next=w.pal.handY[1];
            assert(next>=y && next-y<=34);
            if(i==0)assert(next==y);
            y=next;
        }
        planted();assert(y==215);
        w.hw.playing=false;w.hw.speech=-1;w.hw.mic=Mic::Listening;
        show(20);show(170);
        w.change(Page::Settings);w.change(Page::Home);
        w.hw.mic=Mic::Off;show(10);planted();
    }
    std::puts("PASS paws only across 920 resting and speaking frames, interrupted wave, listening and return home");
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
            if(s==S::Cocoa){
                for(int paw=0;paw<2;++paw){
                    assert(w.pal.handY[paw]<=215);
                    assert(w.hit(w.pal.handX[paw],w.pal.handY[paw])==A::Willow);
                }
            }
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
    shuffled();gestures();steadyPaws();everyFrame();cadence();training();speaking();
}
