#pragma once
#include "world.hpp"
#include <string_view>

namespace port::phrases {
using C=Command;
struct Entry {C id;const char *phrase;};
inline constexpr Entry fixed[]={
 {C::StopRadio,"STOP RADIO"},{C::StopRadio,"STOP THE RADIO"},
 {C::StopRadio,"TURN OFF THE RADIO"},{C::StopRadio,"RADIO OFF"},
 {C::PlayRadio,"PLAY RADIO"},{C::NextStation,"NEXT STATION"},
 {C::PrevStation,"PREVIOUS STATION"},{C::RadioSleep,"RADIO SLEEP TIMER"},
 {C::Nook,"OPEN THE CABIN"},{C::Nook,"GO TO THE CABIN"},
 {C::Study,"STUDY WITH ME"},{C::Study,"START A FOCUS TIMER"},
 {C::Tea,"TAKE A BREAK"},{C::Tea,"START A SHORT BREAK"},
 {C::Breathe,"BREATHE WITH ME"},{C::Breathe,"START BREATHING"},
 {C::Time,"WHAT TIME IS IT"},{C::Time,"TELL ME THE TIME"},
 {C::Morning,"GOOD MORNING"},{C::Morning,"MORNING REPORT"},
 {C::Forecast,"WHAT IS THE WEATHER"},{C::Forecast,"SHOW THE WEATHER"},
 {C::Forecast,"WHATS THE WEATHER"},{C::Forecast,"WEATHER REPORT"},
 {C::Forecast,"WHAT IS THE FORECAST"},
 {C::Timer,"SHOW MY TIMER"},{C::Remaining,"HOW MUCH TIME IS LEFT"},
 {C::Remaining,"TIME REMAINING"},{C::Pause,"PAUSE THE TIMER"},{C::Resume,"RESUME THE TIMER"},
 {C::Cancel,"CANCEL THE TIMER"},{C::Cancel,"STOP THE TIMER"},
 {C::Again,"REPEAT THE TIMER"},{C::Finish,"ALL DONE"},
 {C::AskDuration,"SET A TIMER"},{C::AskDuration,"START A TIMER"},
 {C::Night,"GOOD NIGHT"},{C::Night,"TURN ON NIGHT MODE"},
 {C::Rain,"PLAY RAIN SOUNDS"},{C::Rain,"START RAIN SOUNDS"},
 {C::StopRain,"STOP THE RAIN"},{C::Stop,"STOP PLAYING"},
 {C::Message,"PLAY MY MESSAGE"},{C::Message,"PLAY MY CHRISTMAS NOTE"},
 {C::Message,"PLAY MY GIFT"},{C::Home,"GO HOME"},{C::Home,"SHOW THE CLOCK"},
 {C::Louder,"VOLUME UP"},{C::Quieter,"VOLUME DOWN"},
 {C::MuteMic,"TURN OFF THE MICROPHONE"},{C::MuteMic,"MUTE THE MICROPHONE"},
 {C::Dim,"DIM THE SCREEN"},{C::Bright,"BRIGHTEN THE SCREEN"},{C::Help,"WHAT CAN I SAY"},
 {C::AskDuration,"TIMER"},{C::AskDuration,"SET TIMER"},{C::AskDuration,"START TIMER"},
 {C::Breathe,"BREATHE"},{C::Breathe,"BREATH"},{C::Breathe,"BREATHING"},
 {C::Breathe,"LET US BREATHE"},{C::Breathe,"BREATHING EXERCISE"},
 {C::Rain,"PLAY RAIN"},{C::Rain,"RAIN"},{C::Rain,"START RAIN"},
 {C::StopRain,"STOP RAIN"},{C::StopRain,"RAIN OFF"},{C::StopRain,"STOP RAIN SOUNDS"},
 {C::StopBreathing,"STOP BREATHING"},{C::StopBreathing,"STOP THE EXERCISE"},
 {C::StopRain,"TURN OFF RAIN"},{C::Stop,"STOP IT"},{C::Stop,"CANCEL IT"},
 {C::Cancel,"STOP TIMER"},{C::Cancel,"CANCEL TIMER"},
 {C::Pause,"PAUSE"},{C::Resume,"RESUME"},{C::Remaining,"TIME LEFT"}
};

// Used by the offline demo. Single words with longer forms ("stop rain",
// "stop timer") deliberately stay outside the eager recognition graph.
inline C typed(std::string_view line){
    if(line.substr(0,10)=="hey telly ")line.remove_prefix(10);
    if(line.substr(0,9)=="hi telly ")line.remove_prefix(9);
    if(line=="stop"||line=="cancel")return C::Stop;
    for(auto &entry:fixed){
        size_t i=0;const char* key=entry.phrase;
        while(i<line.size()&&key[i]&&line[i]==(key[i]==' '?' ':key[i]+32))++i;
        if(i==line.size()&&!key[i])return entry.id;
    }
    return C::Invalid;
}
}
