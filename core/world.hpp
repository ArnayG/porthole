#pragma once
#include <stdint.h>

namespace port {
constexpr int width=480, height=320, framePixels=width*height;
constexpr int min(int a,int b) { return a<b?a:b; }
constexpr int max(int a,int b) { return a>b?a:b; }
constexpr int clamp(int n,int lo,int hi) { return min(hi,max(lo,n)); }
constexpr int sq(int n) { return n*n; }
inline bool box(int x,int y,int l,int t,int w,int h) {
    return x>=l && y>=t && x<l+w && y<t+h;
}
// Low-frequency motion without libm. Returns a smooth wave from -256 to +256.
int wave(uint32_t t,int period);
// Angles are in turns/1024. Output is signed Q14.
int sine(int angle);

enum class View : uint8_t {
    Window, Log, Note, Games, Brief, Chase, Echo, Ring, Pause, Result,
    Sound, Wireless, Cable, Settings, Diagnostic
};
enum class Route : uint8_t { Local, Bluetooth, USB };
enum class Cue : uint8_t { None, Click, Knock, Whirr, Pick, Bump, Win, Launch,
                           Pulse0, Pulse1, Pulse2, Pulse3, Test };
enum class Game : uint8_t { Chase, Echo, Ring };
enum class Scene : uint8_t { Orbit, Flight };

struct Hardware {
    bool simulator=false, touch=false, codec=false, audioError=false;
    unsigned ramMB=0, flashMB=0, fps=0, uptime=0;
    Route live=Route::Local;
    bool connected=false, playing=false;
    int level=0;
    char device[18]="Porthole";
    char passkey[7]="";
    int buffered=0;
};

struct Point { int x,y; };
struct StreamItem { int x,y; bool bad,live; };
struct FlightBook {
    uint8_t found=0;
    int best[3]={};
    uint8_t medals=0;
    unsigned visits=0;
};
struct World {
    Hardware hw;
    Scene scene=Scene::Orbit;
    View view=View::Window, lastGame=View::Chase;
    Game game=Game::Chase;
    Route requested=Route::Local;
    Cue cue=Cue::None;
    FlightBook books[2];
    int volume=5, light=8;
    bool quiet=false, flip=false, still=false;
    unsigned now=0, elapsed=0, clock=0, remainder=0, rng=0xd415b3u;
    bool down=false, grab=false, dragged=false, canceled=false;
    int px=0,py=0,sx=0,sy=0,corner=0;
    Point center={240,137};
    unsigned trip=0;
    int bank=0;
    int offsetX=0,offsetY=0,vx=0,vy=0,dx=24000,dy=13700,scale=256,gesture=0,hint=0,quip=0;
    int note=0,blink=0,flash=0,flashX=0,flashY=0;
    int score=0,lives=3,remaining=0;
    bool won=false;
    // Positions in the motion games use 1/100 px; each step lasts 10 ms.
    StreamItem items[12]{};
    int runnerY=16000,aimY=16000,spawn=0,spawned=0,lastY=167,invincible=0;
    int seq[6]{},count=2,answer=0,showAt=0,lit=-1,litMs=0,delay=0;
    bool showing=true;
    bool flying=false,aiming=false;
    int ballX=0,ballY=0,shotVX=0,shotVY=0,flightVY=0;
    unsigned pausedElapsed=0;
    bool soundTest=false;
    bool sky() const {return scene==Scene::Flight;}
    FlightBook &book() {return books[int(scene)];}
    const FlightBook &book() const {return books[int(scene)];}
    bool inGame() const {return view==View::Chase||view==View::Ring||view==View::Echo;}
    int random(int n);
    void advance(unsigned ms);
    void touch(bool pressed,int x,int y);
    void cancelTouch();
    void change(View v);
    void home();
    void toggleScene();
    void inspect(int id);
    void start(Game g);
    void end(bool success);
    void pause();
    void resume();
    void stepGame();
    void aim(int x,int y);
    void pulse(int i);
    Point target() const;
    Point landmark(int i) const;
    void sound(Cue c) {if(!quiet||c==Cue::Test) cue=c;}
    Cue takeSound() {Cue c=cue;cue=Cue::None;return c;}
    void burst(int x,int y) {flashX=x;flashY=y;flash=500;}
private:
    void tick();
    void tap(int x,int y);
};
}
