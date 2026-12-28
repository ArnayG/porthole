#include "paint.hpp"
#include "ambience.hpp"
#include "effects.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <random>

using namespace port;
namespace {
alignas(16) uint8_t atlas[pictures::size];
alignas(16) Color image[framePixels];
Canvas canvas(atlas,image);

void atlasChecks(){
    FILE *f=fopen("firmware/main/atlas.bin","rb");
    assert(f && fread(atlas,1,sizeof atlas,f)==sizeof atlas && fgetc(f)==EOF);
    fclose(f);
    assert(std::size(pictures::images)==72 && std::size(pictures::glyphs)==4*95);
    for(const auto &s:pictures::images){
        assert(s.w>0 && s.h>0 && s.pixels%2==0);
        assert(s.pixels+s.w*s.h*2<=pictures::size);
        if(s.alpha)assert(s.alpha+s.w*s.h<=pictures::size);
        else assert(s.w*s.h==framePixels);
    }
    for(const auto &g:pictures::glyphs)assert(g.offset+g.w*g.h<=pictures::size);
    for(unsigned i=0;i<std::size(pictures::images);i++){
        for(int s:{1,19,60,255,256,366}){
            canvas.blit(i,0,0,s);canvas.blit(i,479,319,s);
            for(int angle:{-777,2,135,255,512,1001}) {
                canvas.turn(i,-10,40,s,angle);canvas.turn(i,449,270,s,angle);
            }
            canvas.blit(i,640,-5,s);canvas.blit(i,-33,241,s);
        }
    }
    for(int cue=1;cue<=int(Cue::Test);cue++){
        Effect e;
        int n=e.trigger(Cue(cue)),peak=0;
        assert(n>0&&n<=18000);
        for(int i=0;i<n;i++)peak=max(peak,__builtin_abs(int(e.next())));
        assert(peak>1000 && e.idle() && !e.next());
    }
}
void advance(World &w,int ms){
    for(;ms>0;ms-=50)w.advance(min(ms,50));
}
void tap(World &w,int x,int y){w.touch(true,x,y);w.touch(false,x,y);}
void controls(){
    World w;
    assert(w.view==View::Window);
    tap(w,240,137);assert(w.gesture>0 && w.takeSound()==Cue::Knock);
    advance(w,2300);
    assert(!w.gesture);
    w.touch(true,238,145);w.touch(true,44,66);advance(w,400);
    assert(w.center.x<150 && w.scale<200);
    w.touch(false,44,66);advance(w,1700);
    assert(w.scale==256 && __builtin_abs(w.center.x-240)<20);
    for(int theme=0;theme<2;theme++){
        assert(!w.book().found && !w.book().medals);
        tap(w,120,281);assert(w.view==View::Log);
        tap(w,130,110);assert(w.hint>0 && w.view==View::Log);
        tap(w,417,45);
        for(int i=0;i<4;i++){
            auto p=w.landmark(i);
            tap(w,p.x,p.y);
            assert(w.view==View::Note && w.note==i);
            paint(w,canvas);
            tap(w,102,253);assert(w.view==View::Log);
            tap(w,i%2?330:140,i>=2?188:113);
            assert(w.view==View::Note && w.note==i);
            tap(w,322,254);assert(w.view==View::Window);
        }
        assert(w.book().found==15);
        tap(w,451,283);assert(w.sky()==!theme);
    }
    tap(w,28,281);assert(w.view==View::Settings);
    tap(w,0,150);tap(w,479,151);tap(w,8,212);tap(w,477,209);
    assert(!w.still && !w.flip && w.view==View::Settings && !w.sky());
    tap(w,193,98);assert(w.light==1);
    tap(w,403,93);assert(w.light==10);
    tap(w,136,153);assert(w.still);
    auto clock=w.clock;
    advance(w,347);assert(w.clock==clock);
    tap(w,331,154);assert(w.flip);
    tap(w,324,212);assert(w.view==View::Diagnostic);
    for(int x:{0,479})for(int y:{0,319})tap(w,x,y);
    assert(w.corner==15);
    tap(w,138,233);assert(w.takeSound()==Cue::Test);
    tap(w,292,250);assert(w.view==View::Window);
    tap(w,340,289);assert(w.view==View::Sound);
    tap(w,312,213);assert(w.view==View::Sound && w.requested==Route::Local);
    w.hw.codec=true;
    tap(w,89,97);tap(w,472,102);tap(w,3,215);tap(w,478,209);
    assert(w.volume==5 && w.requested==Route::Local && w.view==View::Sound);
    tap(w,189,94);assert(w.volume==0);
    tap(w,400,89);assert(w.volume==1);
    tap(w,353,93);assert(w.volume==10);
    tap(w,128,150);w.takeSound();assert(w.quiet);
    tap(w,260,155);assert(w.takeSound()==Cue::Test && w.soundTest);
    assert(!w.ambience && !atmosphere(w));
    tap(w,125,210);assert(w.ambience && atmosphere(w) && w.view==View::Sound);
    w.toggleScene();assert(w.ambience && atmosphere(w));
    tap(w,341,283);tap(w,125,210);assert(!w.ambience && !atmosphere(w));
    tap(w,125,210);tap(w,354,213);
    assert(w.requested==Route::USB && w.view==View::Cable && !atmosphere(w));
    w.hw.live=w.requested;
    tap(w,137,105);assert(w.view==View::Cable);
    paint(w,canvas);w.hw.connected=true;paint(w,canvas);
    tap(w,392,78);assert(w.view==View::Cable);
    tap(w,50,273);assert(w.view==View::Cable && w.requested==Route::USB);
    tap(w,345,250);assert(w.view==View::Window && w.requested==Route::USB);
    tap(w,340,289);tap(w,128,210);
    assert(w.hint>0 && !w.soundTest && w.view==View::Sound && w.requested==Route::USB);
    tap(w,321,210);tap(w,119,248);assert(w.requested==Route::Local && atmosphere(w));
    w.hw.connected=false;w.hw.live=w.requested;
    tap(w,354,213);tap(w,415,46);assert(w.requested==Route::Local && atmosphere(w));
    tap(w,341,283);tap(w,354,213);w.hw.audioError=true;paint(w,canvas);
    tap(w,120,240);assert(!w.hw.audioError && w.requested==Route::Local);
    w=World{};
    assert(!w.sky() && !w.book().found && w.volume==5 && !w.still && !w.flip);
}

void openGame(World& w,int index){
    w.home();tap(w,225,281);assert(w.view==View::Games);
    tap(w,195,105+63*index);assert(w.view==View::Brief && int(w.game)==index);
    tap(w,290,245);assert(w.inGame());
    advance(w,170);
    const auto elapsed=w.elapsed,clock=w.now;
    auto remain=w.remaining;
    tap(w,448,23);assert(w.view==View::Pause);
    advance(w,1420);assert(w.remaining==remain && w.now>clock);
    tap(w,303,255);assert(w.inGame() && w.elapsed==elapsed);
}
void echo(World& w,bool win){
    for(unsigned turn=0;turn<8 && w.inGame();turn++){
        for(int i=0;w.showing&&i<100;i++)w.advance(60);
        assert(!w.showing);
        int count=w.count;
        for(int i=0;i<(win?count:1);i++){
            const int hit=(w.seq[i]+int(!win))%4;
            tap(w,hit%2?391:91,hit<2?118:234);advance(w,150);
        }
    }
    assert(w.view==View::Result && w.won==win && w.score==(win?5:0));
}
void hoops(World &w,bool win){
    w.touch(true,106,201);w.cancelTouch();
    assert(!w.flying && !w.aiming);
    for(int i=0;i<(win?4:3);i++){
        // Search along one vertical line for the middle of a reachable aim band.
        int y=235, options=0,total=0;
        if(win)for(int candidate=51;candidate<=255;candidate++){
            World copy=w;
            tap(copy,220,candidate);advance(copy,1550);
            if(copy.score==w.score+1){options++;total+=candidate;}
        }
        if(win){assert(options>=7);y=total/options;}
        w.touch(true,100,223);w.touch(true,220,y);advance(w,90);
        assert(w.aiming);int guide=w.shotVY;
        w.touch(false,220,y);assert(w.flying);advance(w,210);
        if(!i){
            int bx=w.ballX;w.pause();advance(w,900);w.resume();
            assert(bx==w.ballX && w.flying);
        }
        advance(w,1500);
        assert(w.shotVY==guide);
        assert(win?w.score==i+1:w.lives==2-i);
    }
    assert(w.view==View::Result && w.won==win);
}
void steer(World &w,bool win){
    for(int i=0;w.inGame() && i<1100;i++){
        const StreamItem *next=nullptr;
        for(const auto &s:w.items){
            if(s.live && s.x>=5300 && (!next||s.x<next->x))next=&s;
        }
        if(next)w.touch(true,185,next->bad&&win?(next->y<173?282:73):next->y);
        w.advance(40);
    }
    w.touch(false,185,140);
    assert(w.view==View::Result && w.won==win);
    assert(win?w.score==12:w.lives==0);
}
void games(){
    World w;
    for(int s=0;s<2;s++){
        for(int g=0;g<3;g++){
            openGame(w,g);
            auto play=g==0?steer:(g==1?echo:hoops);
            play(w,false);
            tap(w,302,247);assert(w.inGame());
            play(w,true);assert(w.book().best[g]==w.score);
            tap(w,165,247);assert(w.view==View::Games);
        }
        assert(w.book().medals==7);
        w.toggleScene();
    }
    for(int run=1;run<=100;run++){
        w.rng=run*63543u;
        w.start(Game::Chase);
        steer(w,true);
    }
    w.start(Game::Chase);
    w.remaining=10;w.advance(10);
    assert(w.view==View::Result&&!w.won);
}

void motion(){
    for(int scene=0;scene<2;scene++){
        World w;
        if(scene)w.toggleScene();
        int minx=240,maxx=240,miny=137,maxy=137;
        bool inverted=false;
        Point old=w.center;
        int lx[4]={500,500,500,500},hx[4]={0,0,0,0};
        for(int t=0;t<68000;t+=40){
            w.advance(40);
            int x=w.center.x,y=w.center.y;
            minx=min(x,minx);maxx=max(x,maxx);
            miny=min(y,miny);maxy=max(y,maxy);
            inverted|=(w.bank< -480 && w.bank> -544);
            assert(x>100&&x<380&&y>=72&&y<=194);
            if(scene)assert(y+94*w.scale/256<=239);
            assert(__builtin_abs(old.x-x)<12 && __builtin_abs(old.y-y)<12);
            old=w.center;
            World tapCheck=w;tap(tapCheck,x,y);
            assert(tapCheck.gesture>0);
            for(int i=0;i<4;i++){
                auto p=w.landmark(i);
                lx[i]=min(lx[i],p.x);hx[i]=max(hx[i],p.x);
                auto test=w;tap(test,p.x,p.y);
                assert(test.view==View::Note && test.note==i);
            }
        }
        assert(maxx-minx>=(scene?125:52));
        assert(maxy-miny>=(scene?91:17));
        if(scene)assert(inverted);
        else for(int i=0;i<3;i++)assert(hx[i]-lx[i]>=30);
        printf("Motion · %s x=%d..%d y=%d..%d, all moving taps OK\n",
               scene?"flight":"orbit",minx,maxx,miny,maxy);
        w.still=true;w.home();advance(w,500);
        paint(w,canvas);
        static Color frozen[framePixels];
        memcpy(frozen,image,sizeof image);advance(w,3600);
        paint(w,canvas);assert(!memcmp(frozen,image,sizeof image));
    }
}

void unattended(){
    // A full day per scene, with actual 10 ms simulation ticks. Sample the
    // framebuffer once per virtual hour. The CPU is not being benchmarked.
    constexpr unsigned hour=3600000;
    for(int scene=0;scene<2;scene++){
        World w;w.hw.codec=w.hw.touch=true;
        if(scene)w.toggleScene();
        w.takeSound();w.ambience=true;
        for(unsigned h=1;h<=24;h++){
            for(unsigned i=0;i<hour/40;i++)w.advance(40);
            assert(w.now==h*hour && w.trip==w.now && w.clock==w.now);
            assert(w.view==View::Window && w.sky()==bool(scene));
            assert(w.requested==Route::Local && w.takeSound()==Cue::None);
            assert(w.center.x>0 && w.center.x<480 && w.center.y>0 && w.center.y<250);
            assert(atmosphere(w)!=0 && !w.book().found);
            paint(w,canvas);
        }
        tap(w,w.center.x,w.center.y);
        assert(w.gesture && w.takeSound()==(scene?Cue::Whirr:Cue::Knock));
        // Independently cross the uint32_t wrap (about 49.7 days) with
        // one-shot effects active, exercise the renderer and tap a landmark.
        w.now=w.clock=w.trip=w.elapsed=UINT32_MAX-799u;
        for(int i=0;i<60;i++){w.advance(40);paint(w,canvas);}
        assert(w.now==1600 && w.clock==1600 && w.trip==1600 && !w.gesture && !w.flash);
        auto p=w.landmark(0);tap(w,p.x,p.y);
        assert(w.view==View::Note && w.book().found==1);
        openGame(w,0);steer(w,true);
        assert(w.won && w.requested==Route::Local);
    }
    puts("Standalone operation · 24 simulated hours per scene, timer wrap, gestures, discoveries and games");
}

void soak(){
    std::mt19937 random(974682);
    World w;w.hw.codec=true;
    w.now=w.clock=UINT32_MAX-450;
    for(int step=0;step<64000;step++){
        if(step%601==0){
            w.cancelTouch();w.toggleScene();
            if(step%4!=0)w.start(Game(step%3));
        }
        int x=int(random()%540)-30,y=int(random()%380)-30;
        if(step%13==1)w.cancelTouch();
        if(step%21==9)tap(w,x,y);
        else w.touch((random()&3)!=0,x,y);
        w.advance(unsigned(random()%160));
        w.hw.live=w.requested;w.hw.level=random()%256;
        if((step%29)==0)paint(w,canvas);
        assert(w.light>=1 && w.light<=10 && w.volume>=0 && w.volume<=10);
        assert(w.px>=0 && w.px<width && w.py>=0 && w.py<height);
        assert(w.lives>=0 && w.lives<=3 && w.count<=6 && w.note>=0 && w.note<=3);
    }
}
}
int main(){
    atlasChecks();controls();motion();games();unattended();soak();
    puts("Engine · 72 images, 380 glyphs, audio cues, all controls, 8 discoveries, 6 wins and losses, 100 chase runs, 64,000 pointer events");
}
