#include "world.hpp"

namespace port {
int wave(uint32_t time,int period) {
    int x=int(time%unsigned(period))*1024/period;
    if(x<512)return x*(512-x)/256;
    x-=512;return -(x*(512-x)/256);
}
void World::change(View v) {
    view=v;elapsed=0;hint=0;grab=false;gesture=0;blink=0;soundTest=false;
    if(down)canceled=true;
}
void World::home() {
    change(View::Window);scale=256;vx=vy=0;center={240,137};
    dx=24000;dy=13700;flash=0;
}
void World::toggleScene(){
    scene=sky()?Scene::Orbit:Scene::Flight;
    home(); sound(sky()?Cue::Whirr:Cue::Knock);
}
Point World::landmark(int i) const {
    static constexpr Point sites[]={{86,89},{392,72},{413,208},{74,195},
                                   {82,87},{405,64},{420,175},{53,160}};
    return sites[(sky()?4:0)+clamp(i,0,3)];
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
    // A damped spring brings either companion back toward the center of the glass.
    // Deflecting the center shrinks the figure so a finger can explore the full pane.
    int tmpx=240+(still?0:wave(clock,7300)/21);
    int tmpy=137+(still?0:wave(clock+1600,4350)/39);
    if(grab && dragged) {
        scale=max(169,scale-5);
        int nx=(px+offsetX)*100, ny=(py+offsetY)*100;
        vx=clamp((nx-dx)/4,-525,525);vy=clamp((ny-dy)/4,-450,450);
        dx+=vx;dy+=vy;
    }else{
        if(!grab)scale=min(256,scale+2);
        if(still){dx=tmpx*100;dy=tmpy*100;vx=vy=0;}
        else {
            vx+=(tmpx*100-dx)/175-vx/9; vy+=(tmpy*100-dy)/175-vy/9;
            dx+=vx;dy+=vy;
        }
    }
    const int rx=(sky()?132:102)*scale/256;
    const int ry=(sky()?94:101)*scale/256;
    auto bound=[](int&pos,int&speed,int lo,int hi){
        if(pos<lo*100 || pos>hi*100){speed=-speed/2;pos=clamp(pos,lo*100,hi*100);}
    };
    bound(dx,vx,rx+12,468-rx);bound(dy,vy,ry+(sky()?3:18),246-ry);
    center={dx/100,dy/100};
}

void World::cancelTouch(){
    down=grab=dragged=canceled=aiming=false;
}
void World::touch(bool pressed,int x,int y){
    px=clamp(x,0,479);py=clamp(y,0,319);
    if(pressed && !down) {
        down=true;sx=px;sy=py;canceled=dragged=grab=false;
        if(view==View::Window && py<251 && sq(px-center.x)+sq(py-center.y)<sq(sky()?107:99)){
            grab=true;offsetX=center.x-px;offsetY=center.y-py;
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
    // on the paper margins from changing settings or enabling a radio.
    if(box(x,y,384,13,64,61)) {home();return;}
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
            Route desired=x<245?Route::Wifi:Route::USB;
            if(hw.live!=Route::Local && hw.live!=desired){hint=2800;break;}
            hw.audioError=false;scanPage=-1;
            requested=desired;change(x<245?View::Wireless:View::Cable);
        }
        break;
    case View::Cable: case View::Wireless:
        if(view==View::Wireless && !hw.simulator && hw.codes[0].size && hw.codes[1].size
           && (box(x,y,60,173,205,55)||box(x,y,265,74,162,154))){
            scanPage=1-(scanPage<0?int(hw.connected):scanPage);
        }else if(y>=228){
            if(x<240){requested=Route::Local;change(View::Sound);}
            else home();
        }
        break;
    default:break;
    }
}
}
