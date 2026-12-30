#pragma once
#include <cstdint>

namespace port {
// Preset metadata only. No audio or playback history is stored in flash.
struct Station { const char *name,*place,*url; };
inline constexpr Station stations[]={
    {"KQED","San Francisco","https://streams.kqed.org/kqedradio.mp3"},
    {"NPR","Program Stream","https://npr-ice.streamguys1.com/live.mp3"},
    {"WNYC","New York","https://fm939.wnyc.org/wnycfm"}
};
inline constexpr int stationCount=sizeof(stations)/sizeof(stations[0]);
enum class Air { Silent, Dialing, Buffering, Playing, Retry, Failed };
struct Tuner {
    int selected=0,level=0,nap=0;
    bool wanted=false;
    Air status=Air::Silent;
    int64_t sleepAt=0;
    unsigned session=0;
    const Station &station()const{return stations[selected];}
    void stop(Air state=Air::Silent){
        wanted=false;status=state;level=0;sleepAt=0;nap=0;
    }
    void start(){
        if(++session>0x00fffffeu)session=1;
        wanted=true;status=Air::Dialing;level=0;
    }
    void sleep(int64_t now){
        nap=nap==0?15:nap==15?30:nap==30?60:0;
        sleepAt=nap?now+60000LL*nap:0;
    }
};
}
