#include "world.hpp"

namespace port {
int wave(uint32_t time,int period) {
    int x=int(time%unsigned(period))*1024/period;
    if(x<512)return x*(512-x)/256;
    x-=512;return -(x*(512-x)/256);
}
int sine(int angle) {
    // Parabola plus a correction. No floating point or per-pixel trig.
    int phase=angle&511;
    int a=phase*(512-phase)/4;
    int y=a-(((a*(16384-a))>>14)*225/1000);
    return (angle&512)?-y:y;
}
void World::change(View v) {
    view=v;elapsed=0;hint=0;grab=false;gesture=0;blink=0;soundTest=false;
    if(down)canceled=true;
}
void World::home() {
    change(View::Window);scale=256;vx=vy=0;center={240,137};
    dx=24000;dy=13700;flash=0;trip=0;bank=0;
}
void World::toggleScene(){
    scene=sky()?Scene::Orbit:Scene::Flight;
    home(); sound(sky()?Cue::Whirr:Cue::Knock);
}
Point World::landmark(int i) const {
    static constexpr Point sites[]={{86,89},{392,72},{413,208},{74,195},
                                   {82,87},{405,64},{420,175},{53,160}};
    Point p=sites[(sky()?4:0)+clamp(i,0,3)];
    if(sky()) {
        if(i==0){p.x+=wave(clock,13400)/16;p.y+=wave(clock,7800)/18;}
        if(i==3){p.x+=wave(clock,11400)/21;p.y+=wave(clock,7560)/58;}
    }else{
        // Each distance plane moves at its own rate. Input and rendering
        // share these coordinates, including the exposed part of Earth.
        if(i==0){p.x+=wave(clock,15300)/15;p.y+=wave(clock,10100)/22;}
        if(i==1){p.x-=wave(clock,22300)/11;p.y-=wave(clock,13600)/27;}
        if(i==2){p.x-=wave(clock,18100)/10;p.y-=wave(clock,12600)/15;}
    }
    return p;
}
void World::inspect(int id) {
    note=clamp(id,0,3);book().found|=1u<<note;
    change(View::Note);sound(Cue::Pick);
}

void World::advance(unsigned ms){
    remainder+=ms>120?120:ms;
    while(remainder>=10){remainder-=10;tick();}
}
void World::tick() {
    now+=10;elapsed+=10;
    if(!still) clock+=10;
    gesture=max(0,gesture-10);hint=max(0,hint-10);flash=max(0,flash-10);blink=max(0,blink-10);
    if(inGame()) { stepGame();return; }
    if(view!=View::Window)return;
    if(!grab&&!still)trip+=10;
    int tx=24000,ty=13700,size=256;
    bank=0;
    if(!still && sky()){
        // Two sweeping climbs on each pass. In the middle, fly into the
        // distance for one loop. The tangent sets the plane's pitch.
        const int t=trip%20400;
        const int loop=clamp(t-8600,0,3200);
        const int pass=t-loop;
        const int nearLoop=clamp(1650-max(8600-t,t-11800),0,1650);
        const int blend=(16384-sine(256+nearLoop*512/1650))/2;
        const int turn=loop*1024/3200;
        const int swing=pass*1024/8600;
        tx+=sine(swing)*6600/16384+sine(turn)*6200/16384;
        ty=13200-sine(2*swing)*2670/16384-sine(swing)*440/16384+
            (sine(256+turn)-16384+blend)*4900/16384-blend*500/16384;
        size=233+sine(swing+256)*18/16384-blend*121/16384;
        bank=-turn-((sine(2*swing+256)*40/16384)*(16384-blend))/16384;
    } else if(!still){
        tx+=wave(trip,9400)*12+wave(trip,5300)*2;
        ty+=wave(trip,5680)*4-wave(trip,13700)*2;
    }
    if(grab && dragged) {
        scale=max(169,scale-5);
        int nx=(px+offsetX)*100, ny=(py+offsetY)*100;
        vx=clamp((nx-dx)/4,-525,525);vy=clamp((ny-dy)/4,-450,450);
        dx+=vx;dy+=vy;
    }else{
        if(!grab)scale+=clamp(size-scale,-3,3);
        // Follow the curve directly while flying. After a drag, gently
        // converge on the current position instead of snapping back.
        auto follow=[](int &pos,int &speed,int goal) {
            int delta=goal-pos;
            if(__builtin_abs(delta)<225){pos=goal;speed=0;return;}
            speed=clamp(delta/13,-480,480);
            pos+=speed;
        };
        follow(dx,vx,tx);follow(dy,vy,ty);
    }
    const int rx=(sky()?132:102)*scale/256;
    const int ry=(sky()?94:101)*scale/256;
    auto bound=[](int&pos,int&speed,int lo,int hi){
        if(pos<lo*100 || pos>hi*100){speed=-speed/2;pos=clamp(pos,lo*100,hi*100);}
    };
    bound(dx,vx,rx+12,468-rx);bound(dy,vy,ry+(sky()?2:16),(sky()?239:246)-ry);
    center={dx/100,dy/100};
}

void World::cancelTouch(){
    down=grab=dragged=canceled=aiming=false;
}
void World::touch(bool pressed,int x,int y){
    px=clamp(x,0,479);py=clamp(y,0,319);
    if(pressed && !down) {
        down=true;sx=px;sy=py;canceled=dragged=grab=false;
        if(view==View::Window && py<251 && sq(px-center.x)+sq(py-center.y)<sq((sky()?107:99)*scale/256)){
            // A wingtip can pass over the balloon. Keep the centers of
            // landmarks selectable as the plane banks past them.
            bool landmarkTap=false;
            if(sky() && sq(px-center.x)+sq(py-center.y)>sq(63*scale/256)){
                for(int i=0;i<4;i++){
                    auto p=landmark(i);
                    if(sq(px-p.x)+sq(py-p.y)<sq(21))landmarkTap=true;
                }
            }
            if(!landmarkTap){grab=true;offsetX=center.x-px;offsetY=center.y-py;}
        }
        if(inGame() && px>=422 && py<54){pause();sound(Cue::Click);return;}
        if(view==View::Ring && !delay && !flying && py>=45)aiming=true;
        if(view==View::Echo && py>65 && py<294 && (px<166 || px>314)){
            pulse((py>=180?2:0)+(px>240?1:0));
        }
        if(view==View::Diagnostic) {
            if(px<75&&py<75)corner|=1;
            if(px>=405&&py<75)corner|=2;
            if(px<75&&py>=245)corner|=4;
            if(px>=405&&py>=245)corner|=8;
        }
    }
    if(!down) return;
    if(canceled) { if(!pressed) {down=false;canceled=false;}return; }
    if(sq(px-sx)+sq(py-sy)>sq(8))dragged=true;
    if(view==View::Chase)aimY=clamp(py,65,287)*100;
    if(view==View::Ring && aiming) {
        aim(px,py);
        if(!pressed){aiming=false;flightVY=shotVY;flying=true;sound(Cue::Launch);}
    }
    if(view==View::Settings && box(sx,sy,182,75,244,47))
        light=clamp(1+(px-194)*9/208,1,10);
    if(view==View::Sound && box(sx,sy,179,74,182,48))
        volume=clamp((px-185)*10/164,0,10);
    if(pressed)return;
    down=false;
    if(grab) {
        grab=false;
        if(dragged) {sound(Cue::Whirr);burst(px,py);}
        else {
            quip=book().visits++%6;gesture=1910;sound(sky()?Cue::Whirr:Cue::Knock);
            burst(px,py);
        }
        return;
    }
    if(!dragged&&!inGame())tap(px,py);
}

void World::tap(int x,int y) {
    sound(Cue::Click);
    if(view==View::Window) {
        if(y>=251) {
            if(x<60)change(View::Settings);
            else if(x<166)change(View::Log);
            else if(x<293)change(View::Games);
            else if(x<421)change(View::Sound);
            else toggleScene();
        } else {
            const int radii[8]={62,40,67,41,41,43,57,43};
            for(int i=0;i<4;i++){
                Point pos=landmark(i);
                if(sq(x-pos.x)+sq(y-pos.y)<=sq(radii[(sky()?4:0)+i])){inspect(i);return;}
            }
            burst(x,y);sound(Cue::Pick);hint=1650;
        }
        return;
    }
    if(view==View::Diagnostic) {
        if(box(x,y,92,213,142,52))sound(Cue::Test);
        if(box(x,y,247,213,141,52))home();
        return;
    }
    // Leave a finger-width target around the close mark and keep touches
    // on the paper margins from changing settings.
    if(box(x,y,384,13,64,61)) {
        if(view==View::Cable && !hw.playing && !hw.connected) {
            requested=Route::Local;hw.audioError=false;
        }
        home();return;
    }
    if(!box(x,y,57,74,379,211))return;
    switch(view){
    case View::Log:
        if(box(x,y,61,82,374,158)) {
            int i=(x>=248?1:0)+(y>=162?2:0);
            if(book().found&(1u<<i))inspect(i);
            else {note=i;hint=3200;}
        } else if(y>=242)home();
        break;
    case View::Note:
        if(y>219) {if(x<224)change(View::Log);else home();}
        break;
    case View::Games:
        if(box(x,y,60,79,378,189)){
            game=Game(clamp((y-79)/63,0,2));change(View::Brief);
        }
        break;
    case View::Brief:
        if(y>=214){if(x<224)change(View::Games);else start(game);}
        break;
    case View::Pause:
        if(y>=212){if(x<224)change(View::Games);else resume();}
        break;
    case View::Result:
        if(y>=214){if(x<224)change(View::Games);else start(game);}
        break;
    case View::Settings:
        if(y>=125&&y<183) {
            if(x<236)still=!still;else flip=!flip;
        }
        if(y>=185&&y<240){if(x<236)toggleScene();else{corner=0;change(View::Diagnostic);}}
        break;
    case View::Sound:
        soundTest=false;
        hint=0;
        if(y>=74&&y<124) {
            if(x>=125&&x<179) volume=max(0,volume-1);
            if(x>=361&&x<425)volume=min(10,volume+1);
        }
        if(y>=128&&y<184) {
            if(x<238)quiet=!quiet;
            else if(hw.codec){sound(Cue::Test);soundTest=true;hint=900;}
        }
        if(y>=187&&y<242) {
            if(!hw.codec){hint=2000;break;}
            if(x<240) {
                if(requested==Route::USB){hint=2500;break;}
                ambience=!ambience;
            }else if(x>=242){
                hw.audioError=false;
                requested=Route::USB;change(View::Cable);
            }
        }
        break;
    case View::Cable:
        if(y>=228){
            if(x<240||hw.audioError){requested=Route::Local;hw.audioError=false;change(View::Sound);}
            else home();
        }
        break;
    default:break;
    }
}
}
