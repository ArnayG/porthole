#include "link.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <random>
#include <thread>
using board::AudioLink;

static void put32(uint8_t *p,unsigned n){memcpy(p,&n,4);}
static uint32_t get32(const uint8_t *p){uint32_t n;memcpy(&n,p,4);return n;}
static void begin(AudioLink &q,unsigned token=9){
    uint8_t start[2]={1,uint8_t(token)},s[12]{};
    assert(q.write(start,2));q.status(s);assert(s[1]==token&&!s[2]&&!s[3]);
    int16_t pcm[240];assert(!q.render(pcm,true));q.status(s);
    assert(s[2]==1&&s[3]==128&&!get32(s+4));
}
static bool packet(AudioLink &q,int16_t x,unsigned seq,unsigned mtu=170,unsigned missing=200){
    uint8_t buf[170]={2,9},data[163]{};
    data[0]=uint16_t(x)&255;data[1]=uint16_t(x)>>8;
    put32(buf+2,seq);
    for(unsigned i=0;i<163;){
        unsigned amount=mtu-7;if(amount>163-i)amount=163-i;
        buf[6]=uint8_t(i);memcpy(buf+7,data+i,amount);
        if(i!=missing&&!q.write(buf,7+amount))return false;
        i+=amount;
    }
    return true;
}
static void finish(AudioLink &q,unsigned n){
    uint8_t end[6]={3,9};
    put32(end+2,n);assert(q.write(end,6));
}
static void checkLink(){
    int16_t pcm[240];uint8_t s[12];
    AudioLink q;
    assert(!q.write(nullptr,4));assert(!packet(q,100,0));
    begin(q);
    uint8_t invalid[170]={2,9};invalid[9]=89;
    assert(!q.write(invalid,sizeof invalid));assert(!q.write(invalid,171));
    memset(invalid,0,sizeof invalid);invalid[0]=2;invalid[1]=9;invalid[6]=252;
    assert(!q.write(invalid,20));assert(!packet(q,100,0,20,26));
    assert(!packet(q,100,1)); // out-of-order
    assert(packet(q,-21801,0,20));assert(!packet(q,1,0)); // repeated
    assert(!q.render(pcm,true));finish(q,1);
    for(int i=0;i<4;i++){
        assert(q.render(pcm,true)==240);for(auto v:pcm)assert(v==-21801);
    }
    assert(!q.render(pcm,true));
    q.status(s);assert(s[2]==2&&s[3]==128&&s[4]==1&&!s[8]&&!s[9]&&!s[10]);
    assert(!packet(q,20,1));
    begin(q);
    for(unsigned i=0;i<128;i++)assert(packet(q,12000,i,20+i));
    assert(!packet(q,12000,128));q.status(s);
    assert(!s[3]&&s[8]==128);
    for(unsigned i=0;i<512;i++){
        assert(q.render(pcm,true)==240);
        for(auto v:pcm)assert(v==12000);
    }
    assert(!q.render(pcm,true));q.status(s);
    assert(s[3]==128&&!s[8]&&!s[9]&&s[10]==1);
    assert(packet(q,12000,128));assert(!q.render(pcm,true));
    uint8_t stop=4;assert(q.write(&stop,1));assert(!q.render(pcm,false));
    assert(!q.buffered());
    begin(q);assert(packet(q,32767,0));finish(q,1);assert(q.render(pcm,true));
    begin(q);assert(packet(q,-32768,0));finish(q,1);assert(q.render(pcm,true));
    for(auto v:pcm)assert(v==-32768);
    // Feed malformed and truncated writes under address/UB sanitizers.
    std::mt19937 rand(76428);
    for(int i=0;i<50000;i++){
        uint8_t b[180];
        for(auto &v:b)v=rand();
        b[0]=uint8_t(rand()%5);b[1]=9;
        if(i%3==0)put32(b+2,0);
        q.write(b,rand()%sizeof b);q.render(pcm,true);
    }
}
static void concurrentStream(){
    AudioLink q;
    begin(q);
    constexpr unsigned total=3021;
    std::thread writer([&](){
        for(unsigned i=0;i<total;i++){
            while(!packet(q,int16_t(i),i,20+(i%151)))std::this_thread::yield();
        }
        finish(q,total);
    });
    int16_t pcm[240];
    for(unsigned i=0;i<total*4;){
        if(q.render(pcm,true)){
            assert(pcm[239]==int(i/4));i++;
        }else std::this_thread::yield();
    }
    writer.join();
    assert(!q.buffered());
}
// Read the Apple sender's real control and fragment stream and write 48 kHz
// decoded mono to stdout. Each record is one length byte followed by a write.
static int decode(){
    int16_t pcm[240];
    AudioLink q;
    int n;
    while((n=getchar())!=EOF){
        uint8_t data[256]={};
        if(!n||fread(data,1,n,stdin)!=size_t(n)||!q.write(data,n))return 1;
        if(data[0]==1)assert(!q.render(pcm,true));
        if(q.buffered()>=24)for(int i=0;i<4;i++){
            assert(q.render(pcm,true)==240);assert(fwrite(pcm,2,240,stdout)==240);
        }
    }
    while(q.render(pcm,true))assert(fwrite(pcm,2,240,stdout)==240);
    uint8_t s[12];q.status(s);
    if(s[2]!=2||s[8]||s[10])return 2;
    return 0;
}
int main(int argc,char**){
    if(argc>1)return decode();
    checkLink();concurrentStream();
    printf("Bluetooth · %zu B queue, MTU changes, loss, retries, reset, 50k malformed writes, 3021 concurrent blocks OK\n",sizeof(AudioLink));
}
