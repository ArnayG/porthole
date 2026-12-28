#include "world.hpp"

namespace port {
int World::random(int n) {
    rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
    return int(rng%uint32_t(n));
}

void World::start(Game g) {
    game=g;
    change(g==Game::Chase?View::Chase:g==Game::Echo?View::Echo:View::Ring);
    score=0; lives=3; remaining=35000; won=false; flash=delay=blink=0;
    runnerY=aimY=16200; spawn=120; spawned=0; lastY=160; invincible=0;
    for(auto &a:items) a.live=false;
    showing=true; count=2; showAt=answer=litMs=0; lit=-1;
    for(int i=0;i<6;i++) {
        seq[i]=random(4);
        if(i>1 && seq[i]==seq[i-1] && seq[i]==seq[i-2]) seq[i]=(seq[i]+1)%4;
    }
    if(g==Game::Echo) delay=600;
    ballX=7200; ballY=23500; flying=aiming=false;
    aim(370,97);
}

void World::end(bool success) {
    won=success; auto &b=book();
    b.best[int(game)]=max(score,b.best[int(game)]);
    if(won) b.medals|=1u<<int(game);
    change(View::Result);
    sound(success?Cue::Win:Cue::Bump);
}
void World::pause() {
    if(!inGame()) return;
    pausedElapsed=elapsed;lastGame=view; aiming=false; change(View::Pause);
}
void World::resume() {
    if(view==View::Pause){change(lastGame);elapsed=pausedElapsed;}
}

// Each higher ring is reachable with a throw from the same launch point.
Point World::target() const {
    static constexpr Point goals[]={{326,237},{363,183},{390,228},{337,143}};
    return goals[clamp(score,0,3)];
}

void World::aim(int x,int y) {
    // An angle over a fixed range keeps one-handed aiming possible along
    // the right edge. Use the same fixed-step trajectory as the dotted guide.
    int a=max(x-72,18), b=clamp(235-y,0,235);
    int lo=1,hi=601, d=a*a+b*b;
    while(hi-lo>1) {int m=(lo+hi)/2;if(m*m<=d)lo=m;else hi=m;}
    shotVX=370*a/lo;shotVY=-370*b/lo;
}

void World::pulse(int i) {
    if(showing || delay>0 || i<0 || i>3) return;
    lit=i;litMs=245; sound(Cue(int(Cue::Pulse0)+i));
    if(seq[answer]!=i) {
        if(--lives==0){end(false);return;}
        blink=460; delay=960; answer=showAt=0; showing=true; sound(Cue::Bump);return;
    }
    if(++answer<count) return;
    score++;
    if(count==6){end(true);return;}
    burst(240,157);count++;showing=true;delay=1050;answer=showAt=0;
}

void World::stepGame() {
    if(view==View::Chase) {
        remaining-=10;
        if(remaining<=0) {end(false);return;}
        invincible=max(0,invincible-10);
        runnerY+=clamp(aimY-runnerY,-360,360);
        if((spawn-=10)<=0){
            for(auto &a:items) if(!a.live){
                int y=clamp(lastY+random(293)-146,76,282);
                if(y==lastY) y=y<160?230:102;
                a={50900,y,spawned%3==2,true};lastY=y;spawned++;
                break;
            }
            spawn=970-score*22;
        }
        for(auto &a:items) if(a.live) {
            a.x-=168+score*5;
            if(a.x<-3000){a.live=false;continue;}
            int dist=sq(a.x/100-94)+sq(a.y-runnerY/100);
            if(dist>sq(a.bad?31:42)) continue;
            a.live=false;
            if(a.bad) {
                if(!invincible) {
                    blink=320;invincible=920; sound(Cue::Bump);
                    if(--lives==0) {end(false);return;}
                }
            } else {
                burst(a.x/100,a.y); sound(Cue::Pick);
                if(++score>=12){end(true);return;}
            }
        }
    }
    if(view==View::Echo) {
        litMs=max(0,litMs-10);
        delay=max(0,delay-10);
        if(showing && !delay) {
            if(showAt==count) {showing=false; lit=-1; return;}
            lit=seq[showAt++]; litMs=365; delay=615;
            sound(Cue(int(Cue::Pulse0)+lit));
        }
    }
    if(view==View::Ring) {
        delay=max(0,delay-10);
        if(!flying) return;
        int before=ballX;
        ballX+=shotVX; ballY+=flightVY; flightVY+=3;
        Point g=target();
        if(before<g.x*100 && ballX>=g.x*100 && sq(ballY/100-g.y)<sq(23)) {
            burst(g.x,g.y);sound(Cue::Pick);delay=480;
            if(++score==4){end(true);return;}
        } else if(ballX>=51000 || ballY>=35000 || ballY<-6100) {
            blink=340;delay=480;sound(Cue::Bump);
            if(--lives==0){end(false);return;}
        } else return;
        flying=false;ballX=7200;ballY=23500;
    }
}
}
