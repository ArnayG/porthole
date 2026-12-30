#include "pose.hpp"
#include <initializer_list>
namespace port { namespace motion {

void PawTransition::apply(Hand (&hands)[2],Story scene,int64_t now){
    // A response can interrupt a wave or the listening pose mid-reach.
    // Start at the last actually drawn position, including a partial return.
    if(sampled<0||now<sampled||now-sampled>320)started=-1;
    else if(scene!=previous && (scene==Story::Speak||scene==Story::Listen||previous==Story::Listen)){
        started=now;
        from[0]=last[0];from[1]=last[1];
    }
    if(started>=0 && now-started<260){
        const float k=ease(float(now-started),0,260);
        for(int i=0;i<2;i++){
            auto &a=hands[i];
            const auto &b=from[i];
            a.x=lerp(b.x,a.x,k);a.y=lerp(b.y,a.y,k);
            a.rotation=lerp(b.rotation,a.rotation,k);a.scale=lerp(b.scale,a.scale,k);
            if(k<.5f)a.open=b.open;
        }
    }
    last[0]=hands[0];last[1]=hands[1];previous=scene;sampled=now;
}

void Pose::animate(Story scene,int t,int64_t clock,const Companion &pal){
    using S=Story;using E=Eyes;using M=Mouth;
    breath=swing(clock,3210);
    y=2.8f*breath; x=1.5f*swing(clock,5130);
    sy=1-.009f*breath;
    roll=1.65f*swing(clock,4220);
    // Two unequal blinks separated by a wandering glance.
    const int phase=int(clock%7230);
    squash=1-.955f*(pulse(phase,1390,1470,1510,1630)+pulse(phase,5880,5950,5990,6100));
    gaze=3*pulse(phase,2010,2190,3020,3240)-2*pulse(phase,4670,4760,5280,5600);
    look=-2*pulse(phase,1900,2160,2510,2760);
    ears=3*swing(clock,2920)+9*pulse(phase,3090,3180,3210,3340);
    snout=.84f*swing(clock,1630);
    const int dir=pal.side;
    switch(scene){
    case S::Hello:{
        // A brave attempt at saying hello, then the eyelids win.
        const float k=pulse(t,0,440,1670,2480);
        float tired=pulse(t,1280,2030,3510,4150);
        float wave=swing(t,560,310);
        lift(1,k,79+wave*9,27+6*wave,14+wave*26,1.1f,true);
        x-=5*k;roll-=8*k;roll+=11*tired;
        y-=6*k;y+=23*tired+3*tired*swing(t,1200);
        if(t<1190)lips=M::Laugh;
        if(t>1230&&t<4080)eyes=E::Sleepy;
        lift(-1,pulse(t,1700,2370,3160,3570),-12,76,19,.96f);
        if(t>1940&&t<3340){
            eyes=E::Shut;lips=M::Yawn;talk=.45f+.62f*pulse(t,1940,2440,2910,3340);
        }
        if(t>=3340&&t<3550)eyes=E::Shut;
        if(t>3630&&t<4120){eyes=E::Open;brows=-4;lips=M::O;surprised=true;}
        y-=11*pulse(t,3590,3840,3890,4230);
        break;
    }
    case S::Drift:{
        // Watch a flake, balance it on the nose, hold a sneeze, then ... poof.
        float a=ease(t,0,2430);
        float held=pulse(t,2250,2410,3630,3840);
        float inhale=pulse(t,2650,3510,3620,3900);
        float sneeze=pulse(t,3610,3830,3900,4200);
        float exhale=pulse(t,3940,4240,4300,4880);
        gaze=4*swing(t,1940)*(1-a);look=-5+10*a;
        x+=gaze*1.8f;roll+=10*swing(t,2650)*(1-a);
        brows=-2*a+5*held;
        y+=-6*a-14*inhale+30*sneeze-4*exhale;
        nose+=.22f*inhale+.33f*sneeze;
        sy+=.06f*inhale-.18f*sneeze;sx+=.11f*sneeze;
        roll+=inhale*5*swing(t,215);ears+=inhale*10*swing(t,179);
        for(int d:{-1,1})lift(d,inhale*.65f+sneeze,d*(58+30*sneeze),24,34*d,1.08f,true);
        if(t<3780){
            flake=ease(t,0,300);
            fx=52*swing(t,2090)*(1-a);fy=-124+126*a;spin=270*a;
        }else{
            burst=t-3780;
            if(t<5310){cap=1-ease(t,4930,5310);}
        }
        if(t>800&&t<3570)lips=M::O;
        if(t>2680&&t<4210)eyes=E::Tight;
        if(t>3650&&t<3990)lips=M::Yawn;
        if(t>=4210&&t<4810){lips=M::O;surprised=true;look=-5;}
        if(t>=4810&&t<5580){eyes=E::Happy;lips=M::Laugh;roll+=7*swing(t,345);}
        break;
    }
    case S::Cocoa:{
        float pick=pulse(t,200,1170,5250,6070);
        float sip=pulse(t,1960,2780,3540,4280);
        float wipe=pulse(t,5480,5810,6250,6570);
        steam=pick;
        fx=0;fy=168-77*pick-29*sip;
        y-=6*sip;roll-=4*pick;look=4*pick;
        eyes=t<1350?E::Sleepy:pick>.98f?E::Open:E::Sleepy;
        if(t>1210&&t<2210)lips=M::O;
        if(t>2080&&t<4160){eyes=E::Shut;lips=M::O;}
        if(t>=3380 && t<6170)cream=pulse(t,3380,3580,5900,6170);
        if(t>4380&&t<5300){eyes=E::Happy;lips=M::Smile;hearts=t-4380;}
        // Curl the paws over the rim as the cup rises past the sill.
        // Their undersides stay clear of the navigation strip.
        for(int d:{-1,1})lift(d,pick,d*34,107-13*pick-29*sip,-20*d,.84f);
        if(wipe>0){
            lift(-1,wipe,-30+59*ease(t,5760,6150),39,25);
            eyes=E::Shut;
        }
        if(t>6500&&t<7040){wink=1;lips=M::Tongue;}
        break;
    }
    case S::Hide:{
        float k=pulse(t,230,910,3280,3790);
        float peek=pulse(t,1430,1760,2610,2900);
        y+=12*k-16*pulse(t,3490,3740,3800,4180);
        x+=peek*5;roll+=peek*8;ears-=15*k;
        lift(-1,k,-38,18,18,1.17f);lift(1,k,39+18*peek,17+45*peek,-20,1.17f);
        if(t>620&&t<3500){
            eyes=peek>.48f?E::Open:E::Shut;
            if(peek>.48f){wink=-1;gaze=2;}
        }
        if(t>3490&&t<4560){lips=M::Laugh;eyes=E::Happy;stars=t-3490;}
        break;
    }
    case S::Doze:case S::Bed:case S::Cuddle:{
        const bool night=scene==S::Bed, hug=scene==S::Cuddle;
        const float k=night?1:hug?pulse(t,0,450,2840,3600):pulse(t,1640,3020,pal.length-1890,pal.length-820);
        settle(k);
        if(!night&&!hug){
            const float nod=pulse(t,0,640,700,1050);
            y+=19*nod;roll-=9*nod;
            if(t>690&&t<2230){
                eyes=E::Shut;lips=M::Yawn;talk=.54f+.59f*pulse(t,720,1020,1720,2210);
                lift(-1,pulse(t,720,1210,1970,2300),-19,73,20);
            }
            if(t>=pal.length-1610&&t<pal.length-360){
                lift(1,pulse(t,pal.length-1500,pal.length-1060,pal.length-630,pal.length-350),39,4+5*swing(t,255),-28);
                eyes=E::Shut;roll-=7;
            }
            if(t>=pal.length-360)eyes=E::Open;
        }
        if(hug)hearts=t;
        if(k>.9f){
            float f=smooth(float(clock%3270)/3220.f);
            bubble=.04f+f*.82f;
            if(f>.98f)bubble=0;
            nose+=.065f*breath;
        }
        break;
    }
    case S::Toss:{
        const float prep=pulse(t,160,670,990,1170);
        const float throwUp=pulse(t,810,1260,1570,2040);
        const float catchIt=pulse(t,2400,2700,3150,3640);
        const float bonk=pulse(t,2740,2910,3090,3660);
        y+=12*prep-10*throwUp+22*bonk;
        roll+=4*prep-7*throwUp+6*bonk;
        look=3*prep-6*throwUp-4*catchIt;
        const float u=bound((t-1200)/1580.f);
        fx=lerp(-32,6,u);
        fy=110-85*ease(t,800,1200)-135*4*u*(1-u);
        snowball=pulse(t,280,720,2750,2890);
        lift(-1,prep+throwUp*(1-prep),-54,84-66*throwUp,18-48*throwUp,1,true);
        lift(1,throwUp+catchIt,71,35,-8+42*catchIt,1,true);
        if(t>1000&&t<2750){lips=M::O;gaze=fx*.1f;}
        if(t>=2750){
            burst=t-2750;eyes=t<3690?E::Tight:E::Open;
            if(t>3410&&t<4350)lips=M::Tongue;
            if(t>4350&&t<5010){eyes=E::Happy;lips=M::Laugh;}
        }
        break;
    }
    case S::Dazzle:{
        float a=ease(t,0,2540), b=ease(t,3150,4260);
        float k=pulse(t,940,2260,3200,4200);
        x+=3*k;y-=5*k;roll-=8*k;
        fx=99-180*swing(t,5650)*(.94f-a*.9f)+90*b;fy=-97+133*a-175*b;
        spin=720*a;catching=t<4240;
        gaze=bound(.065f*fx,-5,5);look=bound(.06f*fy,-5,2);
        if(t>760 && t<3810){eyes=E::Stars;lips=M::O;}
        lift(1,k,86,53,21,1,true);
        if(t>3080){stars=t-3080;wink=1;}
        break;
    }
    case S::Boop:{
        float tuck=pulse(t,0,290,480,690);
        float k=pulse(t,440,710,930,1470);
        float laugh=pulse(t,950,1180,1760,2100);
        nose+=tuck*.59f+.15f*k;sy+=k*.08f-tuck*.13f;sx+=tuck*.09f;
        y+=19*tuck-12*k+6*laugh*swing(t,244);roll+=8*laugh;
        eyes=t<470?E::Tight:t<1150?E::Open:t<2000?E::Happy:E::Sleepy;
        if(t<1030)lips=M::O;else if(t<2120)lips=M::Laugh;
        brows=-7*k;gaze=0;look=5*tuck;
        for(int d:{-1,1})lift(d,k,84*d,55,30*d,1.1f,true);
        if(t>505)stars=t-505;
        break;
    }
    case S::Pet:{
        float k=pulse(t,0,190,1400,2310);roll+=k*8*dir;
        y+=k*6*swing(t,730);ears+=k*10*swing(t,406);
        if(t<1780){eyes=E::Happy;lips=M::Smile;hearts=t;}
        if(t>680&&t<1390)lips=M::Tongue;
        break;
    }
    case S::Five:case S::Rise:case S::Win:{
        const bool win=scene==S::Win;
        if(win)t%=2670;
        const float stretch=scene==S::Rise?1-ease(t,0,435):0;
        const float k=pulse(t,0,320,win?1340:930,win?1920:1590);
        y+=39*stretch-11*k+6*k*swing(t,455);x-=dir*7*k;roll-=dir*5*k;
        if(k>.2f){eyes=E::Happy;lips=M::Laugh;}
        if(stretch>.34f){eyes=E::Shut;lips=M::Yawn;}
        for(int d:{-1,1})if(scene!=S::Five||d==dir)
            lift(d,k,84*d,17+7*swing(t,473),d*19+18*swing(t,590),scene==S::Five?1.37f:1.04f,true);
        stars=t-203;
        break;
    }
    case S::Visit:{
        // A penguin peeks over the sill, steals a kiss, dives back out.
        float surprise=pulse(t,1460,1750,2240,2890);
        float lean=pulse(t,2820,3710,5540,6410);
        float kiss=pulse(t,3680,4160,4680,5110);
        visitor=pulse(t,200,1030,5740,6780);
        fx=-124+16*visitor+12*lean+11*kiss;
        fy=165-visitor*93-lean*15-kiss*17+5*swing(t,600);
        guestTilt=-5+visitor*10+kiss*22+5*swing(t,927);
        gaze=-5*visitor;look=5*visitor;roll+=11*surprise-10*lean;
        x+=18*visitor-8*lean;y+=7*lean-9*surprise;
        brows=-5*surprise;
        if(t>1390&&t<2640)lips=M::O;
        if(t>=2640&&t<3640)lips=M::Laugh;
        if(t>=3680&&t<5450){eyes=E::Happy;hearts=t-3770;lips=M::Smile;}
        if(t>5470&&t<6900)wink=-1;
        lift(1,pulse(t,5210,5510,6470,6980),73,48,22+25*swing(t,490),1,true);
        break;
    }
    case S::Avalanche:{
        const float duck=pulse(t,1010,1300,1880,2510);
        const float shake=pulse(t,2500,2880,3330,3800);
        const float jolt=pulse(t,1190,1410,1570,2050);
        frost=pulse(t,1110,1270,3180,3510);
        x+=11*swing(t,346)*shake;
        y+=36*duck+3*shake*swing(t,227);
        roll+=15*swing(t,336)*shake-5*duck;
        sy-=.15f*jolt;sx+=.12f*jolt;ears-=7*duck;
        look=-6*pulse(t,175,690,2630,3300);
        if(t>500&&t<1050)lips=M::O;
        if(duck>.08f||shake>.16f)eyes=E::Tight;
        if(t>1090)burst=t-1090;
        if(t>3150)burst=t-3150;
        if(t>3690&&t<4560){eyes=E::Sleepy;lips=M::Tongue;}
        if(t>4550&&t<5120){eyes=E::Happy;lips=M::Laugh;}
        break;
    }
    case S::Hat:{
        const float drop=ease(t,300,1130);
        const float pull=pulse(t,2110,2810,3600,3890);
        const float tug=pulse(t,3340,3680,4020,4330);
        hat=pulse(t,250,930,3750,4540);
        fx=26*(1-drop)+4*swing(t,438)*pull+85*ease(t,3800,4740);
        fy=-180+171*drop-31*pull-106*ease(t,3530,4310);
        spin=-35*(1-drop)+9*drop+42*ease(t,3600,4520);
        y+=17*pulse(t,970,1210,1360,1870)-10*pull+20*tug;
        roll+=5*pull*swing(t,400);
        if(t<990||t>3900)look=-4;
        if(t>1020&&t<3480)eyes=E::Tight;
        if(t>600&&t<1750)lips=M::O;
        if(t>4200&&t<5150){eyes=E::Happy;lips=M::Laugh;stars=t-4250;}
        for(int d:{-1,1})lift(d,pulse(t,1560,2080,3530,4220),60*d,fy+6,-22*d);
        break;
    }
    case S::Pilot:{
        const float a=ease(t,0,2160),b=ease(t,3390,4560);
        plane=pulse(t,20,640,4110,4650);
        fx=-159+159*a+245*b;fy=29-68*swing(t,2890)*(1-a)-26*a-115*b;
        spin=-35+45*a-31*b;
        gaze=bound(fx*.05f,-5,5);look=-4+7*a-7*b;
        roll+=12*swing(t,4210);x+=8*swing(t,3600);
        if(t>950&&t<2150)lips=M::O;
        if(t>2100&&t<3380){eyes=E::Stars;lips=M::Smile;}
        lift(-1,pulse(t,2400,3170,3580,4090),-30,26,38);
        if(t>3490&&t<4800){wink=-1;lips=M::Laugh;stars=t-3490;}
        break;
    }
    case S::Glance:
        roll+=dir*8*pulse(t,10,480,1010,1830);
        if(t>300&&t<1290){lips=M::Laugh;wink=dir;}
        break;
    case S::Listen:
        roll=-10+1.5f*breath;eyes=E::Open;ears+=8;look=-2;brows=-4;
        lift(1,1,84,-4,-26,.96f,true);break;
    case S::Speak:
        y+=2*swing(clock,410);roll+=4*swing(clock,1930);
        lips=M::Smile;break;
    case S::Rest:
        if(t<1050)eyes=E::Sleepy;
        break;
    }
}
}}
