#pragma once
#include "world.hpp"

namespace board {
constexpr int cols=320, rows=480, strip=16;
static_assert(rows%strip==0 && cols%4==0);
struct Sample {int16_t x,y;bool down;};
inline port::Point landscape(int x,int y,bool flip){
    return flip?port::Point{y,cols-1-x}:port::Point{rows-1-y,x};
}
// A report occupies seven bytes, including the reserved trailing byte.
// A valid contact at (0,0) must not be treated as a release.
inline Sample touchReport(const uint8_t *reports,int count){
    for(int i=0;i<count;i++){
        const uint8_t *p=reports+7*i;
        if(!(p[0]&0x80))continue;
        int x=(int(p[0]&0x3f)<<8)|p[1], y=(int(p[2])<<8)|p[3];
        if(x>cols || y>rows)continue;
        return {int16_t(port::min(cols-1,x)),int16_t(port::min(rows-1,y)),true};
    }
    return {0,0,false};
}

// Transpose a 16-pixel block per source row. The same map drives touch, with
// MADCTL held at zero to avoid relying on the part's inconsistent MV/MX bits.
template<bool Flip>
inline void transpose(uint16_t *dest,const uint16_t *frame,int first) {
    for(int i=0;i<cols;i++){
        const auto a=landscape(i,first,Flip);
        const uint16_t *src=frame+a.y*port::width+a.x;
        for(int j=0;j<strip;j++)
            dest[j*cols+i]=__builtin_bswap16(src[Flip?j:-j]);
    }
}
}
