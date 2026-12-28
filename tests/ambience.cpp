#include "ambience.hpp"
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cstdint>

using namespace port;
struct Capture {
    uint64_t power=0;
    int64_t dc=0;
    uint32_t hash=1;
    int peak=0,step=0,last=0;
    void run(Ambience &a,int count){
        for(int i=0;i<count;i++){
            int v=a.next();
            power+=v*v;dc+=v;hash=hash*16777619u^uint32_t(v);
            peak=max(peak,max(v,-v));
            step=max(step,max(last-v,v-last));last=v;
        }
    }
};
int main(){
    World w;Ambience room;
    assert(room.idle() && !room.next() && !atmosphere(w));
    w.ambience=true;assert(!atmosphere(w));
    w.hw.codec=true;w.quiet=true;
    assert(atmosphere(w)<0);
    w.scene=Scene::Flight;
    assert(atmosphere(w)>0);
    w.requested=Route::USB;assert(!atmosphere(w));
    w.requested=Route::Local;
    w.ambience=false;assert(!atmosphere(w));
    constexpr int duration=48000*24;
    uint32_t lastHash=0;
    for(int mode:{-1,8,42,100,-1}){
        Capture c;
        room.set(mode);c.run(room,duration);
        int mean=int(c.dc/duration);
        auto p=c.power/duration;
        assert(mean>=-32 && mean<=32);
        assert(p>40000 && p<7000000 && c.peak<=10000);
        assert(c.step<3500 && c.hash!=lastHash);
        lastHash=c.hash;
    }
    room.set(0);Capture fade;
    assert(!room.idle());fade.run(room,8192);
    assert(room.idle() && fade.last==0 && fade.power>0);
    for(int i=0;i<48000;i++)assert(!room.next());
    // A long unattended session changing view, power, scene and mute.
    uint32_t r=234781;
    for(int i=0;i<25000;i++){
        r=1664525u*r+1013904223u;
        room.set(int(r%135)-25);
        for(int j=0;j<240;j++){
            auto v=room.next();assert(v>=-10000 && v<=10000);
        }
    }
    puts("Standalone sound · cabin, engine load, crossfades, levels, DC, silence and USB priority");
}
