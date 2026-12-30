#include "s3_io.hpp"
#include "ambience.hpp"

namespace {
std::atomic<bool> streamDone{false};
void streamClient(void *){
    // Alternate channels so that -6000 appears only with the intended
    // stereo-to-mono mix and the default master gain (5/10).
    int16_t packet[480];
    for(int i=0;i<480;i++)packet[i]=i%2?-4000:-20000;
    fromUSB=0;
    for(int chunk=0;chunk<180;chunk++){
        CHECK(host.output_cb(reinterpret_cast<uint8_t*>(packet),sizeof packet,host.cb_ctx)==ESP_OK);
        wait(5);
    }
    CHECK(fromUSB>12000);
    streamDone=true;
    vTaskDelete(nullptr);
}

void checkLocal(const port::World& w,bool plane){
    CHECK(w.sky()==plane && w.quiet && w.ambience && port::atmosphere(w)!=0);
    CHECK(!mounted && !host.output_cb && w.hw.live==port::Route::Local);
    // Let all one-shot UI cues decay, then measure continuous I2S output.
    wait(400);
    unsigned start=samples.load(),signal=audible.load();
    wait(120);
    unsigned n=samples.load()-start;
    CHECK(n>=960 && audible.load()-signal>n*8/10);
    printf("RIG standalone %s ambience without host, %u samples OK\n",plane?"flight":"cabin",n);
}

void testCable(const port::World &w){
    CHECK(mounted && w.hw.connected && w.hw.live==port::Route::USB);
    static int16_t stereo[2400];
    for(int i=0;i<2400;i++)stereo[i]=i%2?-4000:-20000;
    wait(85);
    auto push=[](){
        CHECK(host.output_cb(reinterpret_cast<uint8_t*>(stereo),sizeof stereo,host.cb_ctx)==ESP_OK);
    };
    fromUSB=0;host.set_mute_cb(1,host.cb_ctx);push();wait(80);CHECK(!fromUSB);
    host.set_volume_cb(100,host.cb_ctx);host.set_mute_cb(0,host.cb_ctx);push();
    for(int i=0;i<100 && fromUSB<900;i++)wait(5);
    CHECK(fromUSB>=900);
    printf("RIG UAC callbacks, mute, volume, downmix and I2S samples OK\n");
}
}

extern "C" void observe(port::World &w){
    using V=port::View;
    CHECK(ampOn && w.hw.touch && w.hw.codec && duty && samples>0);
    CHECK(frames<440 && !w.hw.audioError && w.hw.ramMB==8 && w.hw.flashMB==16);
    enum Check {None,Wave,Plane,Corners,Cabin,Flight,Silent,Stopped,Cable,USBHome,Stream,Steer,Pause,Orbit,LocalGame};
    struct Tap {int x,y; V after; Check check=None;};
    constexpr Tap steps[]={
        {240,137,V::Window,Wave},{25,285,V::Settings},{336,210,V::Diagnostic},
        {17,17,V::Diagnostic},{445,20,V::Diagnostic},{28,292,V::Diagnostic},{452,288,V::Diagnostic},
        {163,235,V::Diagnostic},{310,235,V::Window,Corners},
        {352,287,V::Sound},{140,155,V::Sound},{108,207,V::Sound,Cabin},
        {416,48,V::Window},{451,282,V::Window,Flight},
        {220,286,V::Games},{190,114,V::Brief},{315,254,V::Chase,LocalGame},
        {224,234,V::Chase,Steer},{445,25,V::Pause},{416,48,V::Window},
        {350,287,V::Sound},{108,207,V::Sound,Silent},
        {311,212,V::Cable,Cable},{322,247,V::Window,USBHome},{350,287,V::Sound},
        {333,214,V::Cable},{145,253,V::Sound,Stopped},{311,212,V::Cable,Cable},
        {330,250,V::Window},{220,286,V::Games},{190,114,V::Brief},{315,254,V::Chase,Stream},
        {224,234,V::Chase,Steer},{445,25,V::Pause,Pause},{416,48,V::Window},{350,287,V::Sound},
        {313,211,V::Cable},{129,245,V::Sound,Stopped},{420,43,V::Window,Plane},{448,281,V::Window,Orbit}
    };
    constexpr unsigned count=sizeof steps/sizeof steps[0];
    static unsigned i=0,activeFrames=0,buttonStart=0;
    static bool down=false;
    if(frames==2){
        CHECK(w.view==V::Window && !w.sky() && !w.ambience && !w.quiet && w.volume==5);
        CHECK(w.requested==port::Route::Local && !host.output_cb && !mounted);
        printf("RIG DEFAULTS local boot, no host, no ambience\n");fflush(stdout);
    }
    if(i==count){
        // Physical BOOT release should flip on a short press and open Board
        // check on a long press. The test invokes the actual debounce code.
        unsigned elapsed=w.now-buttonStart;
        if(elapsed<155)bootPressed=true;
        else if(elapsed<355)bootPressed=false;
        else if(elapsed<1720){CHECK(w.flip);bootPressed=true;}
        else if(elapsed<1920)bootPressed=false;
        else{
            CHECK(w.flip && w.view==V::Diagnostic);
            printf("RIG PASS %u contacts, %u frames, %u samples, free internal %u, free PSRAM %u\n",
                   i,frames,samples.load(),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
            fflush(stdout);
            for(;;)wait(100);
        }
        return;
    }
    if(w.down){
        // The original three-poll debounce converted this one touch into
        // two presses. Keep the I2C reader running while the UI is busy.
        if(!down && steps[i].check==Flight){
            const unsigned finger=contact.exchange(0);
            wait(44);contact=finger;wait(36);
            printf("RIG injected 44 ms contact dropout over the theme button\n");
        }
        down=true;contact=0;return;
    }
    if(down){
        down=false;
        CHECK(w.view==steps[i].after);
        switch(steps[i].check){
        case Wave: CHECK(w.gesture);break;
        case Plane: CHECK(w.sky());break;
        case Corners:
            CHECK(w.corner==15 && audible>0);
            printf("RIG I2C panel, all four corners, gestures, task queues and ES8311 OK\n");
            break;
        case Cabin:
            printf("RIG CUT cabin\n");fflush(stdout);
            checkLocal(w,false);break;
        case Flight: checkLocal(w,true);break;
        case LocalGame:
            CHECK(w.inGame() && port::atmosphere(w)>0 && !host.output_cb);
            printf("RIG CUT game\n");fflush(stdout);
            checkLocal(w,true);break;
        case Silent: {
            CHECK(!w.ambience && !host.output_cb);
            wait(300);
            auto baseline=audible.load();
            wait(100);CHECK(baseline==audible);
            printf("RIG no USB until requested, silence and game on power alone OK\n");break;
        }
        case Cable: testCable(w);break;
        case USBHome: CHECK(mounted);break;
        case Stopped: CHECK(!mounted && w.hw.live==port::Route::Local);break;
        case Stream:
            CHECK(w.quiet && w.hw.live==port::Route::USB);
            CHECK(xTaskCreatePinnedToCore(streamClient,"usb-sender",6144,nullptr,3,nullptr,0)==pdPASS);
            break;
        case Steer: CHECK(w.aimY==23400);break;
        case Pause: CHECK(activeFrames>=5);printf("RIG USB playback during %u live game frames OK\n",activeFrames);break;
        case Orbit: CHECK(!w.sky());break;
        case None: break;
        }
        if(++i==count){buttonStart=w.now;return;}
    }
    if(steps[i].check==Pause && !streamDone){
        CHECK(w.view==V::Chase);
        if(w.hw.playing && w.hw.level>0 && ++activeFrames==3){
            printf("RIG CUT stream\n");fflush(stdout);
        }
        return;
    }
    contact=1+steps[i].y*480+steps[i].x;
}
