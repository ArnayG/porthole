#pragma once
#include "world.hpp"

namespace port {
// One control word crosses from the drawing task to the 48 kHz audio task.
// 0 means quiet, -1 is cabin ventilation, positive values are engine load.
inline int atmosphere(const World &w){
    if(!w.ambience || !w.hw.codec || w.requested!=Route::Local)return 0;
    if(!w.sky())return -1;
    if(w.inGame())return 64;
    if(w.view!=View::Window)return 56;
    return clamp(55+(w.scale-220)/3+(144-w.center.y)/3+(w.grab?22:0),8,100);
}

// Continuous non-musical foley. No stored samples or per-frame restarts.
// Both scenes share a band-limited air noise. A small fan vibrates in the
// cabin. Uneven blade pulses and a changing motor speed give flight its
// separate sound. Gains slew across changes for a quiet transition.
class Ambience {
    uint32_t noise=0xa769ad35u,shaft=0,fan=0,drift=0;
    int gust=0,air=0,rumble=0,engine=0,cabin=0,load=56*1024;
    int mode=0;
    static int follow(int value,int target,int step){
        return value+clamp(target-value,-step,step);
    }
    static int rotor(uint32_t phase){
        const int x=(phase>>22)&511;
        const int y=x*(512-x)/4;
        return phase&0x80000000u?-y:y;
    }
public:
    void set(int control){mode=clamp(control,-1,100);}
    bool idle()const{return !mode&&!cabin&&!engine;}
    int16_t next(){
        if(idle())return 0;
        engine=follow(engine,mode>0?8192:0,1);
        cabin=follow(cabin,mode<0?8192:0,1);
        noise^=noise<<13;noise^=noise>>17;noise^=noise<<5;
        int white=int(noise>>16)-32768;
        air+=(white-air)/6;
        rumble+=(air-rumble)/24;
        gust+=(rumble-gust)/96;
        drift+=15217u; // slow airflow variation
        int wind=rotor(drift)/1024;
        int sample=0;
        if(cabin){
            fan+=uint32_t(15600000+wind*5300+gust*35);
            int hum=rotor(fan)/24+rotor(fan*2)/68;
            int vent=(rumble-gust)/2+(air-rumble)/15;
            sample+=(hum+vent)*(116+wind)/128*cabin/8192;
        }
        if(engine){
            if(mode>0)load=follow(load,mode*1024,3);
            int power=load/1024;
            shaft+=uint32_t(2690000+power*14200+gust*55+wind*1910);
            int blade=rotor(shaft)/512;
            int motor=rotor(shaft*3)/14+rotor(shaft*6)/27+rotor(shaft*9)/67;
            int wash=(rumble-gust)/2+(air-rumble)/10;
            sample+=(motor+wash)*(92+blade)/128*(75+power)/145*engine/8192;
        }
        return int16_t(clamp(sample,-10000,10000));
    }
};
}
