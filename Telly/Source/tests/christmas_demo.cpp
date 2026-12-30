// Christmas walkthrough. All pixels except the touch indicator come from
// the device renderer. No network, stream, speaker or microphone is opened.
#include "atlas.hpp"
#include "mixer.hpp"
#include "slide.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace port;
static Color a[framePixels],b[framePixels],visible[framePixels];
static void finger(int x,int y){
    for(int j=-13;j<=13;j++)for(int i=-13;i<=13;i++){
        int r=i*i+j*j;
        if(r>169||unsigned(x+i)>=width||unsigned(y+j)>=height)continue;
        auto &pixel=visible[(y+j)*width+x+i];
        if(r>=144)pixel=0x10e4;
        else if(r>=90)pixel=0xffff;
        else pixel=((pixel&0xf7de)>>1)+0x7a67;
    }
}
int main(){
    auto load=[](const char *name,size_t size){
        std::vector<uint8_t> data(size);
        FILE *in=std::fopen(name,"rb");assert(in);
        assert(std::fread(data.data(),1,size,in)==size);std::fclose(in);return data;
    };
    auto art=load("main/art.bin",atlas::bytes),clips=load("main/words.bin",words::bytes);
    FILE *out=std::fopen("checks/christmas.pcm","wb");assert(out);
    willow::Mixer mixer(clips.data());
    int16_t data[2*willow::frames];
    World w;Pages pages;auto &h=w.hw;
    h.touch=h.store=h.codec=true;
    w.giftQueued=true;w.pal.seed(620);w.welcome();
    Color *front=a,*back=b;
    int frame=0,spoken=0,greetings=0;
    auto frames=[&](int n,int x=-1,int y=-1){
        while(n-->0){
            h.playing=mixer.playing();h.speech=mixer.mouth();spoken+=h.speech>14;
            w.advance(frame++*20);
            if(w.phrase.used){
                assert(w.phrase.holiday);greetings++;
                mixer.replace({w.phrase,nullptr,0,false});w.phrase={};
            }
            if(w.giftChanged){
                w.giftChanged=false;
                if(w.page==Page::Settings)w.message("Gift on next startup");
            }
            pages.render(w,art.data(),front,back);
            if(pages.active())pages.slide.compose(visible,back,front);
            else std::memcpy(visible,front,sizeof visible);
            if(x>=0)finger(x,y);
            assert(std::fwrite(visible,sizeof visible,1,stdout)==1);
            for(int j=0;j<2;j++){
                mixer.mix(data,w.volume,false);
                for(int k=0;k<willow::frames;k++)assert(std::fwrite(data+k*2,2,1,out)==1);
            }
        }
    };
    auto tap=[&](Action expected,int x,int y,int after){
        assert(w.hit(x,y)==expected);
        w.touch(true,x,y);frames(8,x,y);w.touch(false,x,y);frames(after);
    };
    frames(365);assert(w.tour==1 && greetings==1 && spoken>10 && spoken<80);
    tap(Action::Willow,143,61,112);
    for(int i=2;i<=4;i++){tap(Action::TourNext,383,279,155);assert(w.tour==i);}
    tap(Action::Skip,386,277,83);assert(w.page==Page::Home&&!w.giftQueued);
    tap(Action::Settings,28,29,83);
    tap(Action::GiftMode,387,214,111);assert(w.giftQueued);
    std::fclose(out);
    std::fprintf(stderr,"PASS Christmas intro, %d mouth frames, four steps, Home and Gift Mode. %d frames total.\n",spoken,frame);
}
