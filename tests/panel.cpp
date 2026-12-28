#include "panel_math.hpp"
#include "st77922.hpp"
#include <cassert>
#include <cstdio>
using namespace board;
using namespace port;

static uint16_t frame[framePixels], stripBuffer[cols*strip];

int main(){
    for(auto &r:panelInit)assert(r.size<=sizeof(r.data));
    assert(panelInit[18].cmd==0x71 && panelInit[18].data[0]==0xd0);
    assert(panelInit[20].cmd==0xbe && panelInit[20].data[2]==0x9d);
    for(int i=0;i<framePixels;i++)frame[i]=uint16_t((i*173u)^(i>>5));
    for(int flip=0;flip<2;flip++){
        bool used[framePixels]{};
        for(int y=0;y<rows;y+=strip){
            if(flip) transpose<true>(stripBuffer,frame,y);
            else transpose<false>(stripBuffer,frame,y);
            for(int j=0;j<strip;j++)for(int x=0;x<cols;x++){
                int v=y+j;
                uint8_t bytes[]={uint8_t(0x80|(x>>8)),uint8_t(x),uint8_t(v>>8),uint8_t(v),1,5,0};
                auto contact=touchReport(bytes,1);
                assert(contact.down && contact.x==x && contact.y==v);
                auto mapped=landscape(contact.x,contact.y,flip);
                assert(mapped.x==(flip?v:479-v) && mapped.y==(flip?319-x:x));
                int output=mapped.x+width*mapped.y;
                assert(output>=0 && output<framePixels && !used[output]);
                used[output]=true;
                const auto *raw=reinterpret_cast<const uint8_t*>(stripBuffer+x+j*cols);
                assert(raw[0]==frame[output]>>8 && raw[1]==(frame[output]&255));
            }
        }
        for(bool pixel:used)assert(pixel);
    }
    const uint8_t raw[]={0,15,0,245,0,0,0, 0x81,0x40,1,0xe0,0,0,0};
    assert(!touchReport(raw,0).down && !touchReport(raw,1).down);
    auto edge=touchReport(raw,2);
    assert(edge.down && edge.x==319 && edge.y==479);
    const uint8_t out[]={0x81,0x41,0,10,0,0,0};
    assert(!touchReport(out,1).down);
    puts("Both rotations · 307,200 RGB565 pixels and touch coordinates agree");
}
