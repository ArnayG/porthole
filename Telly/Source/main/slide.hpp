#pragma once
#include "panel_math.hpp"
#include <cstring>

namespace port {
// A sheet slides over the page below it. Each 16-pixel vertical strip is
// read directly by the panel's existing DMA pass. No 480x320 blend or
// full redraw is needed for intermediate frames.
struct Slide {
    static constexpr int strip=board::strip, length=218;
    int distance=0;
    struct Band {bool old;int x;};
    Band source(int x)const{
        if(distance>0){
            const int edge=width-distance;
            if(x>=edge)return {false,x-edge};
            return {true,x+distance/4};
        }
        if(distance<0){
            const int edge=-distance;
            if(x>=edge)return {true,x-edge};
            return {false,x+(width-edge)/4};
        }
        return {false,x};
    }
    int edge()const{return distance<0?-distance:width-distance;}
    // At most one outgoing strip crosses the seam. Every other strip
    // follows the same fast transpose as a normal frame, even if the
    // source has shifted by an odd number of pixels.
    template<bool Flip>
    void pack(Color *out,const Color *old,const Color *current,int row)const{
        const int x=Flip?row:width-strip-row;
        if(edge()>x && edge()<x+strip){
            for(int j=0;j<strip;++j){
                auto src=source(Flip?x+j:x+strip-1-j);
                const Color *p=(src.old?old:current)+src.x;
                for(int y=0;y<height;y++)
                    out[j*height+(Flip?height-1-y:y)]=__builtin_bswap16(p[y*width]);
            }
        }else{
            auto src=source(x);
            board::transpose<Flip>(out,src.old?old:current,Flip?src.x:width-strip-src.x);
        }
    }
    // The laptop needs only two copies per row. Both paths use the
    // same moving boundary, with a slower page underneath.
    void compose(Color *out,const Color *old,const Color *current)const{
        for(int x=0;x<width;){
            const int n=(x?width:edge())-x;
            auto src=source(x);
            for(int y=0;y<height;y++)
                std::memcpy(out+y*width+x,(src.old?old:current)+y*width+src.x,sizeof(Color)*n);
            x+=n;
        }
    }
    static int amount(int64_t ms){
        if(ms<0||ms>=length)return 0;
        // Smoothstep measured in real time. A delayed frame catches up
        // instead of making the user wait for a fixed number of frames.
        const int64_t t=ms+18,range=length+18,cube=range*range*range;
        const int p=int((width*t*t*(3*range-2*t)+cube/2)/cube);
        return p>=width?0:max(1,p);
    }
};
struct Pages {
    Page last=Page::Home;
    bool edit=false,initialized=false;
    Guide guide=Guide::Dial;
    int sheet=0,tour=0;
    int64_t began=-1;
    int dir=1;
    Slide slide;
    static int depth(Page p){
        switch(p){
        case Page::Home:return 0;
        case Page::PlayGame:case Page::Voice:case Page::Network:case Page::Breathe:
        case Page::Gift:case Page::SetTime:return 2;
        case Page::Radio:case Page::Teach:case Page::Help:return 3;
        default:return 1;
        }
    }
    static bool eligible(Page p){
        switch(p){
        // Never retain secret entry screens in a transition. Interruptions,
        // recording, a finished countdown and deliberate confirmations cut in.
        case Page::Keyboard:case Page::Record:case Page::Review:case Page::Erase:
        case Page::ConfirmNetwork:case Page::Forget:case Page::Unwrap:case Page::Finished:
        case Page::Teach:case Page::Campus:case Page::CityChoice:return false;
        default:return true;
        }
    }
    void cancel(){began=-1;slide={};}
    bool active()const{return began>=0;}
    // Swap the two buffers only at a page boundary. Reusing the first one
    // immediately handles a second navigation without nesting animations.
    bool render(World &w,const uint8_t *art,Color *&front,Color *&back,bool motion=true){
        const bool inGuide=last==Page::Radio&&w.page==last;
        const bool turn=inGuide && guide==w.radio.view && !w.radio.player() && sheet!=w.radio.sheet;
        const bool touring=last==Page::Welcome&&w.page==last&&tour!=w.tour;
        const bool changed=initialized&&(last!=w.page||edit!=w.timerEditor||touring||
            (inGuide && guide!=w.radio.view)||turn);
        bool start=false;
        if(changed){
            dir=(last==w.page?!w.timerEditor:depth(w.page)<depth(last))?-1:1;
            if(touring)dir=tour<w.tour?1:-1;
            if(inGuide)dir=turn?w.radio.dir:w.radio.view==Guide::Dial||guide==Guide::Genres?-1:1;
            cancel();
            if(motion && back && eligible(w.page)&&eligible(last) && !w.hw.talking()){
                auto *tmp=back;back=front;front=tmp;
                began=w.now;start=true;
            }
            w.dirty=true;
        }
        if(!initialized){w.dirty=true;initialized=true;}
        last=w.page;edit=w.timerEditor;guide=w.radio.view;sheet=w.radio.sheet;tour=w.tour;
        if(active()&&!start){
            const int d=motion&&!w.down?Slide::amount(w.now-began)*dir:0;
            if(d!=0){
                if(slide.distance==d)return false;
                slide.distance=d;return true;
            }
            cancel();w.dirty=true;
        }
        if(!w.dirty)return false;
        paint(w,art,front);
        if(start)slide.distance=dir*Slide::amount(0);
        return true;
    }
};
}
