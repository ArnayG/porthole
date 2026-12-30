#pragma once
#include <cstdint>

namespace port {
enum class Story : uint8_t { Hello, Drift, Cocoa, Hide, Doze, Toss, Dazzle, Visit, Avalanche, Hat, Pilot, Rest,
                              Boop, Pet, Five, Rise, Cuddle, Glance, Speak, Listen, Win, Bed };
struct Companion {
    Story scene=Story::Hello;
    int64_t began=0;
    int length=4360;
    int side=1,px=130,py=110,trail=0;
    int64_t heldAt=-1;
    int pinX=192,pinY=71;
    bool onPin=false,onNose=false;
    int whichPaw=0;
    int noseX=130,noseY=115,handX[2]={83,178},handY[2]={216,216};
    uint32_t dice=0xa80eb101u;
    unsigned left=0;
    Story previous=Story::Hello;
    bool firstSet=true;
    void seed(uint32_t mix){dice^=mix;random();firstSet=false;}
    bool holding()const{return heldAt>=0;}
    static constexpr int duration(Story s){
        switch(s){
        case Story::Hello:return 4360;
        case Story::Drift:return 5930;
        case Story::Cocoa:return 7180;
        case Story::Hide:return 5150;
        case Story::Doze:return 11800;
        case Story::Toss:return 5410;
        case Story::Dazzle:return 5150;
        case Story::Visit:return 7530;
        case Story::Avalanche:return 5470;
        case Story::Hat:return 6100;
        case Story::Pilot:return 5700;
        case Story::Rest:return 6000;
        case Story::Boop:return 2450;
        case Story::Pet:return 2360;
        case Story::Five:return 1900;
        case Story::Rise:return 2120;
        case Story::Cuddle:return 3690;
        case Story::Glance:return 1970;
        default:return 3700;
        }
    }
    void begin(Story s,int64_t now){
        scene=s;began=now;length=duration(s);
    }
    int age(int64_t now)const{
        return now<=began?0:now-began>length?length:int(now-began);
    }
    uint32_t random(){
        dice^=dice<<13;dice^=dice>>17;dice^=dice<<5;
        if(!dice)dice=0x7010e7aa;
        return dice;
    }
    void rest(int64_t now){
        begin(Story::Rest,now);length=5000+int(random()%2001u);
    }
    void step(int64_t now){
        if(holding()||now<began+length)return;
        // A short quiet beat separates sketches. Every set has all ten,
        // and the last one of a set may not open the next set.
        if(scene!=Story::Rest){
            rest(now);return;
        }
        const Story keys[]={Story::Drift,Story::Cocoa,Story::Hide,Story::Doze,Story::Toss,
                         Story::Dazzle,Story::Visit,Story::Avalanche,Story::Hat,Story::Pilot};
        constexpr unsigned n=sizeof(keys)/sizeof(keys[0]);
        if(!left)left=(1u<<n)-1;
        unsigned valid=left;
        for(unsigned j=0;j<n;j++)if(keys[j]==previous)valid&=~(1u<<j);
        const unsigned count=unsigned(__builtin_popcount(valid));
        unsigned rank=firstSet?0:random()%count,which=0;
        firstSet=false;
        for(;which<n;which++)if((valid&(1u<<which)) && rank--==0)break;
        left&=~(1u<<which);
        previous=keys[which];begin(previous,now);
        if(scene==Story::Doze)length+=int(random()%5400);
    }
    void surprise(int64_t now){
        scene=Story::Rest;length=0;began=now;step(now);
    }
    void startTouch(int64_t now,int x,int y){
        heldAt=now;px=x;py=y;trail=0;
        onPin=near(x,y,pinX,pinY,24);
        onNose=near(x,y,noseX,noseY,23);
        whichPaw=near(x,y,handX[1],handY[1],34)?1:near(x,y,handX[0],handY[0],34)?-1:0;
    }
    void move(int x,int y){
        const int dx=x>px?x-px:px-x,dy=y>py?y-py:py-y;
        if(dx+dy>2){trail+=dx+dy;if(trail>6000)trail=6000;px=x;py=y;}
    }
    static bool near(int x,int y,int a,int b,int radius){
        const int u=x-a,v=y-b;return u*u+v*v<=radius*radius;
    }
    // True also requests the standard clock/weather or one voice command.
    bool finishTouch(int64_t now,int x,int y,int sx,int sy){
        move(x,y);
        const int64_t held=heldAt<0?0:now-heldAt;
        heldAt=-1;
        side=sx<noseX?-1:1;
        if(sy>163 && sy-y>55 && held<950){begin(Story::Toss,now);return false;}
        if(trail>28){begin(Story::Pet,now);return false;}
        if(held>=560){begin(Story::Cuddle,now);return false;}
        if(onPin){surprise(now);return false;}
        if(scene==Story::Doze||scene==Story::Cuddle){begin(Story::Rise,now);return false;}
        if(whichPaw){side=whichPaw;begin(Story::Five,now);return false;}
        if(onNose){begin(Story::Boop,now);return false;}
        if(sy<77){begin(Story::Pet,now);return false;}
        begin(Story::Glance,now);return true;
    }
};
}
