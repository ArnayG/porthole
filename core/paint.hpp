#pragma once
#include "world.hpp"
#include "pictures.hpp"

namespace port {
using Color=uint16_t;
constexpr Color rgb(unsigned h) {
    return Color(((h>>8)&0xf800)|((h>>5)&0x07e0)|((h>>3)&0x001f));
}
constexpr Color ink=rgb(0x192239),blue=rgb(0x344569),white=rgb(0xfffdf3),
    paper=rgb(0xfff3d4),gold=rgb(0xffc752),orange=rgb(0xff9357),
    pink=rgb(0xff7463),mint=rgb(0x80e1cb),teal=rgb(0x17666b),muted=rgb(0x51546b);

struct Number {
    char data[12];
    int start;
    explicit Number(unsigned n) : data{},start(11){
        do {data[--start]=char('0'+n%10);n/=10;} while(n);
    }
    operator const char*()const{return data+start;}
};
class Canvas {
public:
    const uint8_t *atlas;
    Color* fb;
    Canvas(const uint8_t *a, Color* f):atlas(a),fb(f){}
    void backdrop(int id);
    void fade();
    void rect(int x, int y, int w, int h, Color c);
    void circle(int cx, int cy, int radius, Color c);
    void stroke(int x,int y,int xx,int yy,int r,Color c);
    void pill(int left,int top,int w,int h,Color c,int r=9);
    void blit(int id,int x,int y,int scale=256);
    void turn(int id,int x,int y,int scale,int angle,int ox=0,int oy=0);
    void trim(bool sky);
    void glyph(pictures::Font f,int x,int baseline,const char* str,Color c=ink);
    static int length(pictures::Font f,const char *str);
    void center(pictures::Font f,int x,int baseline,const char *str,Color c=ink){
        glyph(f,x-length(f,str)/2,baseline,str,c);
    }
    void button(int x,int y,int w,const char *str,Color c, pictures::Font f=pictures::Pen, int h=40);
};
void paint(const World &world,Canvas canvas);
}
