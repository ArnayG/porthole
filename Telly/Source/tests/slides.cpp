#include "slide.hpp"
#include "panel_math.hpp"
#include "atlas.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>
using namespace port;
static Color old[framePixels],fresh[framePixels],result[framePixels];
int main(){
    for(int i=0;i<framePixels;i++){old[i]=Color(i*47);fresh[i]=Color(100+i*43);}
    for(int d=1-width;d<width;d++){
        Slide slide{d};slide.compose(result,old,fresh);
        for(int flip=0;flip<=1;flip++){
            for(int i=0;i<board::rows;i+=board::strip){
                Color packed[board::cols*board::strip]{};
                if(flip)slide.pack<true>(packed,old,fresh,i);
                else slide.pack<false>(packed,old,fresh,i);
                for(int j=0;j<board::cols*board::strip;j++){
                    Point q=board::landscape(j%board::cols,i+j/board::cols,flip);
                    assert(packed[j]==__builtin_bswap16(result[q.y*width+q.x]));
                }
            }
        }
    }
    std::vector<uint8_t> art(atlas::bytes);
    auto *f=std::fopen("main/art.bin","rb");
    assert(f&&std::fread(art.data(),1,art.size(),f)==art.size());std::fclose(f);
    auto *front=old,*back=fresh;
    // The actual display sees the global clock advance as well as the
    // initial wave. An isolated pose at time zero would freeze the snow.
    {
        World boot;boot.hw.touch=boot.hw.store=boot.hw.codec=true;
        boot.pal.seed(42);boot.advance(765);
        Pages start;
        assert(start.render(boot,art.data(),front,back)&&!start.active());
        auto *image=std::fopen("checks/first14.rgb","wb");
        assert(image && std::fwrite(front,sizeof(Color),framePixels,image)==framePixels);
        std::fclose(image);
    }
    World w;Pages pages;
    assert(pages.render(w,art.data(),front,back)&&!pages.active());
    w.act(Action::Games);
    int last=0,count=0;
    for(int ms=0;ms<=224;ms+=16){
        w.advance(ms);
        if(!pages.render(w,art.data(),front,back))continue;
        if(!pages.active())break;
        assert(last<pages.slide.distance);last=pages.slide.distance;++count;
    }
    assert(count>=9&&!pages.active());
    w.act(Action::Back);assert(pages.render(w,art.data(),front,back)&&pages.slide.distance<0);
    w.touch(true,261,274);assert(pages.render(w,art.data(),front,back)&&!pages.active());
    w.cancelTouch();w.change(Page::Keyboard);assert(pages.render(w,art.data(),front,back)&&!pages.active());
    w.change(Page::Timer);assert(pages.render(w,art.data(),front,back)&&!pages.active());
    w.change(Page::Games);assert(pages.render(w,art.data(),front,back,false)&&!pages.active());
    w.change(Page::Home);back=nullptr;assert(pages.render(w,art.data(),front,back)&&!pages.active());
    std::puts("PASS all 959 pixel positions in both orientations, forward, back, interruption, sensitive pages, reduced motion and low memory.");
}
