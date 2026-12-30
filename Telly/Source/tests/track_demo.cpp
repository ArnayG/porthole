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
            if(r.wanted){r.status=Air::Playing;r.level=25+(frame/4*13)%66;}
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
    auto song=[&](Track track){
        assert(r.updateTrack(r.tag(),track,w.now));w.dirty=true;
    };
    r.selected=54;r.favorites=r.bit(54);
    frames(26);tap(240,280);assert(w.page==Page::Radio);
    tap(380,280,21);assert(r.wanted);
    song({"Moonlit Postcards","Juniper & the Pines"});frames(96);
    tap(240,109,89);assert(r.view==Guide::Song);
    song({"Lanterns Along the Midnight Railway","Last Ferry & the Northern Lights"});frames(110);
    tap(46,25,32);assert(r.view==Guide::Dial);
    tap(46,25,85);assert(w.page==Page::Home);
    song({"Tundra Lights","North Ferry"});frames(55);
    tap(356,129,65);assert(r.view==Guide::Song);
    swipe(373,91);assert(r.selected==55&&!r.track.present()&&r.view==Guide::Dial);
    song({"The Little Red Sled","Polar Coast"});frames(68);
    tap(380,280,37);assert(!r.wanted&&!r.track.present());
    std::fprintf(stderr,"PASS %d frames of sample song changes, big type, clock, swipe and stop. No audio or sockets.\n",frame);
}
