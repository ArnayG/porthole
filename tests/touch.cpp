#include "touch_filter.hpp"
#include <cassert>
#include <cstdio>

using board::Sample;
struct Panel {
    board::TouchFilter filter;
    port::World world{};
    uint32_t ms=0;
    int downs=0,ups=0;
    Sample last{};
    void report(Sample s={},unsigned elapsed=8){
        ms+=elapsed;
        Sample p=filter.update(ms,s);
        if(p.down!=last.down){if(p.down)++downs;else ++ups;}
        if(p.down!=last.down || (p.down && (p.x!=last.x || p.y!=last.y))){
            auto xy=board::landscape(p.x,p.y,world.flip);
            world.touch(p.down,xy.x,xy.y);
        }
        last=p;
    }
    void finger(int x=452,int y=282,unsigned elapsed=8){
        if(world.flip) report({int16_t(319-y),int16_t(x),true},elapsed);
        else report({int16_t(y),int16_t(479-x),true},elapsed);
    }
    void empty(unsigned scans=10){while(scans--)report();}
};

int main(){
    // A held finger, with repeated dropouts as long as 8 blank reports.
    // The old driver released after only 3, clicking the corner repeatedly.
    for(int flip=0;flip<2;flip++)for(unsigned gap=1;gap<=8;gap++){
        Panel p;p.world.flip=flip;p.ms=0xffffffd0u;
        p.finger();
        assert(p.world.down && p.downs==1);
        for(int n=0;n<100;n++){
            p.empty(gap);p.finger(451+n%3,283-n%3);
            assert(!p.world.sky() && p.downs==1 && p.ups==0);
        }
        p.empty();
        assert(!p.world.down && p.world.sky() && p.downs==1 && p.ups==1);
    }
    // A second burst just after lift must never click, even if it continues
    // beyond the guard. A deliberate repeat after a clean lift must work.
    for(int ms=80;ms<=160;ms++){
        Panel p;p.finger();p.empty(9);assert(p.world.sky());
        p.finger(459,285,ms-72);
        for(int i=0;i<40;i++)p.finger(458,285);
        p.empty();
        assert(p.downs==(ms<136?1:2) && p.ups==p.downs);
        assert(p.world.sky()==(ms<136));
    }
    {
        // No global lockout. A different target can open the next page
        // immediately, even if it is the next scan after release.
        Panel p;p.finger(23,283);p.empty(9);
        assert(p.world.view==port::View::Settings);
        p.finger(336,210);p.empty(9);
        assert(p.world.view==port::View::Diagnostic && p.ups==2);
    }
    {
        Panel p;p.finger(353,285);p.empty(9);
        assert(p.world.view==port::View::Sound);
        p.finger(190,95);p.empty(7);p.finger(349,95);p.empty();
        assert(p.world.volume==10 && p.downs==2 && p.ups==2);
    }
    {
        // Long gaps without enough clean samples, transfer errors, and
        // disconnect/reconnect with a finger still held must not commit.
        Panel p;p.finger();p.report({},1000);p.report({},1000);p.report({},1000);
        p.filter.missed();p.empty(8);p.finger();
        assert(p.ups==0 && !p.world.sky());
        p.filter.disconnect();p.world.cancelTouch();p.last.down=false;
        p.finger(452,282,1500);p.empty();assert(!p.world.down && !p.world.sky());
        p.finger();p.empty();assert(p.world.sky() && p.downs==2 && p.ups==1);
    }
    {
        // A stationary hold cannot auto-repeat. With slow polls the lift
        // still needs four reports, even when time wraps to zero.
        Panel p;p.ms=0xffffff80u;p.finger();p.report({},24);p.report({},24);p.report({},24);
        assert(p.downs==1 && p.ups==0);p.report({},24);assert(p.ups==1);
        p.finger(451,282,40);p.empty(9);assert(p.ups==2);
    }
    puts("Touch · single taps, held contacts, flicker, repeat taps, rapid navigation, drag, faults and timer wrap passed");
}
