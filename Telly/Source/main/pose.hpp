#pragma once
#include "companion.hpp"
#include <cmath>

namespace port {
namespace motion {
inline float bound(float a,float lo=0,float hi=1){return a<lo?lo:a>hi?hi:a;}
inline float lerp(float a,float b,float n){return a+(b-a)*n;}
inline float smooth(float x){x=bound(x);return x*x*(3-2*x);}
inline float ease(float t,float a,float b){return smooth((t-a)/(b-a));}
inline float pulse(float t,float a,float b,float c,float d){return ease(t,a,b)-ease(t,c,d);}
inline float swing(int64_t t,int period,int delay=0){return sinf(float((t-delay)%period)*(6.2831853f/period));}
inline int round(float f){return int(f+(f<0?-.5f:.5f));}
enum class Eyes { Open, Sleepy, Happy, Shut, Tight, Stars };
enum class Mouth { Smile, Laugh, O, Yawn, Tongue };
struct Hand { float x,y,rotation=0,scale=1;bool open=false; };
// Per-home-screen history. Never shared with small cubs on other pages.
struct PawTransition {
    Hand last[2]{},from[2]{};
    int64_t sampled=-1,started=-1;
    Story previous=Story::Rest;
    void apply(Hand (&hands)[2],Story scene,int64_t now);
};
struct Pose {
    float x=0,y=0,roll=0,sx=1,sy=1,breath=0,ears=0,brows=0,gaze=0,look=0,squash=1,nose=1,snout=0;
    float cosy=0,steam=0,cream=0,talk=1,flake=0,cap=0;
    float snowball=0,bubble=0,visitor=0,hat=0,frost=0,plane=0,guestTilt=0;
    float fx=0,fy=0,spin=0;
    Eyes eyes=Eyes::Open;
    Mouth lips=Mouth::Smile;
    int wink=0;
    int burst=-1,hearts=-1,stars=-1;
    bool catching=false,surprised=false;
    Hand paws[2]={{-45,107,-5},{45,107,5}};
    void lift(int dir,float k,float targetX,float targetY,float degrees=0,float grow=1,bool high=false){
        Hand &a=paws[dir==1];a.x=lerp(a.x,targetX,k);a.y=lerp(a.y,targetY,k);
        a.rotation=lerp(a.rotation,degrees,k);a.scale=lerp(1,grow,k);
        a.open=k>.47f && high;
    }
    void settle(float k){
        cosy=k;
        y+=k*(47+breath*2);
        sx+=.067f*k;sy-=.077f*k;roll+=k*5;
        eyes=k>.53f?Eyes::Shut:Eyes::Sleepy;
        lift(-1,k,-34,108,-7,1.06f);lift(1,k,34,109,7,1.06f);
    }
    void animate(Story scene,int t,int64_t clock,const Companion &pal);
};
}
}
