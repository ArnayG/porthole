#include "paint.hpp"
#include "effects.hpp"
#include "ambience.hpp"

using namespace port;
namespace {
World state;
Ambience room;
alignas(16) uint8_t atlas[pictures::size];
alignas(16) uint16_t pixels[framePixels];
int16_t samples[18000];
}
#define API extern "C" __attribute__((visibility("default")))
API void setup(int reduced) {
    state=World{};room=Ambience{};
    state.hw.simulator=state.hw.touch=state.hw.codec=true;
    state.hw.flashMB=16;state.hw.ramMB=8;
    state.still=reduced;
}
API uint8_t *assets(){return atlas;}
API unsigned asset_bytes(){return pictures::size;}
API void pointer(int held,int x,int y){state.touch(held,x,y);}
API void cancel_touch(){state.cancelTouch();}
API void switch_channel(){state.toggleScene();}
API void start_motion(){state.still=false;}
API void screen_flip(){state.flip=!state.flip;}
API void set_volume(int vol){state.volume=clamp(vol,0,10);state.sound(Cue::Click);}
API void pause_game(){state.pause();}
API void escape_view(){
    if(state.inGame())state.pause();
    else if(state.view==View::Pause)state.resume();
    else state.home();
}
API int read_state(int key) {
    switch(key){
    case 0:return int(state.view);
    case 1:return int(state.scene);
    case 2:return state.volume;
    case 3:return state.light;
    case 4:return state.flip;
    case 5:return int(state.requested);
    case 6:return state.score;
    case 7:return int(state.book().found);
    case 8:return state.won;
    case 9:return state.quiet;
    case 10:return int(state.game);
    case 11:return state.still;
    case 12:return state.ambience;
    default:return -1;
    }
}
API uint16_t *frame(unsigned ms,int fps,int level,int playing) {
    state.hw.fps=fps;
    state.hw.live=state.requested;
    state.hw.playing=state.hw.live==Route::USB && playing;
    state.hw.level=state.hw.playing?level:0;
    state.advance(ms);
    paint(state,Canvas(atlas,pixels));
    return pixels;
}
API int16_t *effects(){return samples;}
API int cue_samples() {
    Effect e;
    int n=e.trigger(state.takeSound());
    for(int j=0;j<n;j++)samples[j]=e.next();
    return n;
}
// Share the scratch buffer with cue_samples(). The browser copies each
// block synchronously, then schedules it on the AudioContext timeline.
API int atmosphere_samples(){
    room.set(atmosphere(state));
    if(room.idle())return 0;
    constexpr int n=2400;
    for(int i=0;i<n;i++)samples[i]=room.next();
    return n;
}
API void go_home(){state.home();}
API void stop_source(){state.requested=Route::Local;state.home();}
