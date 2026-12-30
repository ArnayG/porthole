#pragma once
#include <cstdint>
#include <ctime>
namespace port {
// City center only, never a device location reading. The clock is
// independent of weather availability and follows US Pacific DST rules.
inline constexpr char homeCity[]="Palo Alto, CA";
inline constexpr int homeLatE4=374419,homeLonE4=-1221430;
inline int pacificOffset(int64_t epoch){
    const std::time_t t=std::time_t(epoch);
    std::tm stamp{};
    if(!gmtime_r(&t,&stamp))return -28800;
    const int month=stamp.tm_mon+1;
    if(month<3 || month>11)return -28800;
    if(month>3 && month<11)return -25200;
    const int first=1+(stamp.tm_mday-1-stamp.tm_wday+7)%7;
    const int transition=first+(month==3?7:0);
    const bool after=stamp.tm_mday>transition ||
        (stamp.tm_mday==transition && stamp.tm_hour>=(month==3?10:9));
    return after==(month==3)?-25200:-28800;
}
}
