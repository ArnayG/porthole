// Run from Source with the renderer, e.g. clang++ -std=c++17 -O2 -Imain
// main/paint.cpp main/world.cpp main/pose.cpp ../Verification/layout_test.cpp
// -o /tmp/telly-layout && /tmp/telly-layout
#include "world.hpp"
#include "atlas.hpp"
#include <vector>
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace port;
static Color base[framePixels],actual[framePixels];
static std::vector<uint8_t> art(atlas::bytes);
static void render(World w,Color *dst){
    paint(w,art.data(),dst);
    for(int i=0;i<w.targets;++i){
        const auto &b=w.buttons[i];
        assert(w.hit(b.x+b.w/2,b.y+b.h/2)==b.action);
    }
}
static void compare(const World &w,int x,int y,int widthPx,int heightPx){
    World reference=w;
    reference.radio.track={"Small","Label"};
    render(reference,base);render(w,actual);
    bool different=false;
    for(int row=0;row<height;row++)for(int col=0;col<width;col++){
        int n=width*row+col;
        if(base[n]==actual[n])continue;
        different=true;
        assert(col>=x&&col<x+widthPx&&row>=y&&row<y+heightPx);
    }
    assert(different);
}
int main(){
    FILE *source=std::fopen("main/art.bin","rb");assert(source);
    assert(std::fread(art.data(),1,art.size(),source)==art.size());std::fclose(source);
    int cases=0;
    for(int n=0;n<stationCount;n++){
        World w;w.hw.touch=w.hw.store=w.hw.codec=w.hw.online=true;w.hw.epoch=1798217220;
        w.advance(1230);w.act(Action::Radio);
        auto &r=w.radio;r.selected=n;
        w.act(Action::AirPlay);r.status=Air::Playing;r.level=n*7%97;
        Track track;
        const char *test="W\xcf\xf1g\xd6' \xc1" "bc\xe9 Xyz00";
        for(int i=0;i<128;i++)track.title[i]=test[(i+n)%std::strlen(test)];
        for(int i=0;i<96;i++)track.artist[i]=test[(i+n+7)%std::strlen(test)];
        assert(r.updateTrack(r.tag(),track,w.now));
        const auto start=w.now;
        for(int offset:{0,2550,11110,37555,90123}){
            w.advance(start+offset);
            assert(r.onAir());
            w.page=Page::Radio;r.view=Guide::Dial;compare(w,161,94,280,52);
            r.view=Guide::Song;compare(w,33,119,414,101);
            w.page=Page::Home;r.view=Guide::Dial;compare(w,263,110,196,52);
            cases+=3;
        }
    }
    std::printf("PASS %d comparisons of maximum-length title and artist text at five scroll positions across all 60 stations. Pixels outside the text windows unchanged.\n",cases);
}
