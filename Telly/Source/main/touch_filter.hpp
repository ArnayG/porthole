#pragma once
#include "panel_math.hpp"

namespace board {
// A physical contact can disappear for several consecutive status reports.
// Track time in the reader task so slow display frames cannot shorten a lift.
class TouchFilter {
    static constexpr uint32_t liftMs=64, rearmMs=136;
    static constexpr int radius=28;
    Sample point{};
    uint32_t firstEmpty=0,lastContact=0;
    unsigned emptyCount=0;
    bool suppress=false,guard=false;
public:
    // An I2C failure provides no evidence of a lift. After losing the panel,
    // require an actual lift before permitting the held finger to act again.
    void missed(){emptyCount=0;}
    void disconnect(){
        point.down=false;emptyCount=0;guard=false;suppress=true;
    }
    Sample update(uint32_t now,Sample raw){
        if(raw.down){
            emptyCount=0;
            if(guard){
                const int dx=raw.x-point.x,dy=raw.y-point.y;
                suppress=now-lastContact<rearmMs && dx*dx+dy*dy<=radius*radius;
                guard=false;
            }
            lastContact=now;
            // Discard a nearby echo through its lift. Expiring a cooldown
            // while that same finger is down would generate a second press.
            if(!suppress)point=raw;
        }else if(point.down||suppress){
            if(emptyCount++==0)firstEmpty=now;
            if(emptyCount>=4 && now-firstEmpty>=liftMs){
                guard=point.down;
                suppress=false;
                point.down=false;
            }
        }else if(guard && now-lastContact>=rearmMs)guard=false;
        return point;
    }
};
struct TouchEvent {Sample point;bool cancel;};
}
