// Silent demonstration. All pixels except the touch indicator come from
// the device renderer. No network, stream, speaker or microphone is opened.
#include "atlas.hpp"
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
    std::vector<uint8_t> art(atlas::bytes);
    FILE *in=std::fopen("main/art.bin","rb");assert(in);
    assert(std::fread(art.data(),1,art.size(),in)==art.size());std::fclose(in);
    World w;auto &r=w.radio;Pages pages;
    w.hw.touch=w.hw.store=w.hw.codec=w.hw.online=true;w.hw.practiceOnly=true;
    w.hw.epoch=1798217220;w.manualMinute=508;w.manualAt=0;w.pal.seed(2001);
    Color *front=a,*back=b;
    int frame=0;
    auto frames=[&](int n,int x=-1,int y=-1){
        while(n-->0){
            w.advance(++frame*25);
            if(r.wanted)r.status=Air::Playing;
            pages.render(w,art.data(),front,back);
            if(pages.active())pages.slide.compose(visible,back,front);
            else std::memcpy(visible,front,sizeof visible);
            if(x>=0)finger(x,y);
            assert(std::fwrite(visible,sizeof visible,1,stdout)==1);
        }
    };
    auto tap=[&](int x,int y,int after=38){
        assert(w.hit(x,y)!=Action::None);
        w.touch(true,x,y);frames(7,x,y);w.touch(false,x,y);frames(after);
    };
    auto swipe=[&](int x,int dest){
        for(int i=0;i<=12;i++){
            int at=x+(dest-x)*i/12;
            w.touch(true,at,113);frames(1,at,113);
        }
        w.touch(false,dest,113);frames(32);
    };
    frames(30);tap(240,280);assert(w.page==Page::Radio);
    tap(240,204);assert(r.view==Guide::Genres);
    tap(239,284);assert(r.sheet==13&&r.view==Guide::All);
    tap(442,173);assert(r.saved(54)); // Groove Salad
    tap(146,174);assert(!r.wanted&&r.selected==54);
    swipe(365,110);assert(r.selected==55);
    tap(420,103);assert(r.saved(55));
    tap(163,27);swipe(395,89);assert(r.sheet==14);
    tap(440,173);assert(r.saved(58));
    tap(288,28,55);assert(r.view==Guide::Favorites&&r.count()==3);
    tap(127,79);assert(r.onlyFavorites&&r.selected==54);
    swipe(109,367);assert(r.selected==58);
    swipe(365,120);assert(r.selected==54);
    frames(30);assert(!r.wanted&&w.request==Request::None);
    std::fprintf(stderr,"PASS %d frames of radio touch navigation. Three example stars, no audio or sockets.\n",frame);
}
