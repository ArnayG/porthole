#include "stream.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
using namespace board;
int main(){
    Stream<4> s;
    int16_t values[10];
    assert(s.room()==4 && !s.available() && !s.pop(values,2));
    uint8_t stereo[]={0x00,0x80,0x00,0x80, 0xff,0x7f,0xff,0x7f,
                      0x00,0x80,0xff,0x7f, 0x02,0x00,0x04,0x00};
    assert(!s.enqueue<1>(nullptr,2) && !s.enqueue<2>(stereo,14) && !s.enqueue<1>(stereo,15));
    assert(s.enqueue<2>(stereo,16) && !s.room() && s.available()==4);
    assert(!s.enqueue<2>(stereo,4));
    assert(s.pop(values,3)==3);
    assert(values[0]==-32768 && values[1]==32767 && values[2]==0);
    assert(s.enqueue<2>(stereo,8));
    assert(s.pop(values,6)==3 && values[0]==3 && values[1]==-32768 && values[2]==32767);
    assert(s.enqueue<1>(stereo,6));s.clear();assert(!s.available() && s.room()==4);
    // A long stream crosses many wraps. Race the writer against
    // differently sized consumer chunks using the same queue as the board.
    Stream<32768> network;
    constexpr unsigned packets=3072, size=4096;
    std::thread producer([&]{
        uint8_t data[size*2];
        for(unsigned n=0;n<packets;n++){
            for(unsigned j=0;j<size;j++){
                auto sample=n*size+j;
                data[2*j]=sample&255;data[2*j+1]=(sample>>8)&255;
            }
            while(!network.enqueue<1>(data,sizeof data))std::this_thread::yield();
        }
    });
    for(unsigned k=0;k<size*packets;){
        int16_t block[240];
        unsigned count=network.pop(block,240);
        for(unsigned i=0;i<count;i++,k++)assert(uint16_t(block[i])==uint16_t(k));
        if(!count)std::this_thread::yield();
    }
    producer.join();assert(network.available()==0);
    puts("Audio · USB stereo downmix, underflow, flush and 12,582,912 ordered mono samples across concurrent tasks");
}
