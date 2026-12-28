#include "paint.hpp"

namespace port {
using namespace pictures;

static inline Color mix(Color fg, Color bg, uint32_t a){
    if(a>=248)return fg;
    uint32_t f=(uint32_t(fg)|(uint32_t(fg)<<16))&0x07e0f81f;
    uint32_t b=(uint32_t(bg)|(uint32_t(bg)<<16))&0x07e0f81f;
    uint32_t t=(b+(((f-b)*((a+4)>>3))>>5))&0x07e0f81f;
    return Color(t | (t>>16));
}
void Canvas::backdrop(int id) {
    __builtin_memcpy(fb,atlas+images[id].pixels,framePixels*sizeof(Color));
}
void Canvas::fade() {
    for(int i=0;i<framePixels;i+=2){
        uint32_t pair;
        __builtin_memcpy(&pair,fb+i,sizeof pair);
        pair=((pair&0xf7def7de)>>1)+0x08450845;
        __builtin_memcpy(fb+i,&pair,sizeof pair);
    }
}
void Canvas::rect(int x,int y,int w,int h,Color c) {
    int right=min(x+w,width),end=min(y+h,height);
    x=max(0,x);
    if(x>=right)return;
    for(int i=max(0,y);i<end;++i){
        Color *q=fb+i*width;
        for(int j=x;j<right;++j)q[j]=c;
    }
}
void Canvas::circle(int x,int y,int r,Color c) {
    if(!r){rect(x,y,1,1,c);return;}
    int span=r;
    for(int i=0;i<=r;i++){
        while(span>0&&sq(span)+sq(i)>sq(r)+r/2)--span;
        rect(x-span,y+i,2*span+1,1,c);
        if(i)rect(x-span,y-i,2*span+1,1,c);
    }
}
void Canvas::stroke(int x,int y,int endX,int endY,int r,Color c) {
    int dx=__builtin_abs(endX-x), sx=x<endX?1:-1;
    int dy=-__builtin_abs(endY-y), sy=y<endY?1:-1;
    int err=dx+dy;
    for(;;) {
        circle(x,y,r,c);
        if(x==endX && y==endY)break;
        int w=2*err;
        if(w>=dy){err+=dy;x+=sx;}
        if(w<=dx){err+=dx;y+=sy;}
    }
}
void Canvas::pill(int x,int y,int w,int h,Color c,int r){
    r=min(min((h-1)/2,(w-1)/2),r);
    if(r<=0){rect(x,y,w,h,c);return;}
    rect(x+r,y,w-2*r,h,c);
    rect(x,y+r,w,h-2*r,c);
    for(int a=0;a<2;a++)for(int b=0;b<2;b++)circle(a?x+r:x+w-r-1,b?y+r:y+h-r-1,r,c);
}

// Source and destination are native-endian RGB565. Coverage is one byte per
// pixel. Full-size drawings use a sequential fast path for the PSRAM bus.
void Canvas::blit(int id,int x,int y,int scale) {
    if(scale<1)return;
    const Sprite &s=images[id];
    const int w=(s.w*scale+128)>>8,h=(s.h*scale+128)>>8;
    x-=w/2;y-=h/2;
    const int x0=max(0,-x), x1=min(w,width-x);
    const int y0=max(0,-y), y1=min(h,height-y);
    if(x1<=x0||y1<=y0)return;
    const Color *src=reinterpret_cast<const Color*>(atlas+s.pixels);
    const uint8_t *mask=atlas+s.alpha;
    if(scale==256){
        for(int row=y0;row<y1;row++) {
            const uint8_t *a=mask+row*s.w+x0;
            const Color *in=src+row*s.w+x0;
            Color *out=fb+(y+row)*width+(x+x0);
            for(int j=0;j<x1-x0;j++) {
                if(!s.alpha||a[j]>=248)out[j]=in[j];
                else if(a[j]>=5)out[j]=mix(in[j],out[j],a[j]);
            }
        }
        return;
    }
    const unsigned du=(unsigned(s.w)<<16)/w,dv=(unsigned(s.h)<<16)/h;
    for(int row=y0;row<y1;row++) {
        const int off=int(((row*dv+dv/2)>>16)*s.w);
        Color *out=fb+(y+row)*width+(x+x0);
        unsigned u=du*x0+du/2;
        for(int j=0;j<x1-x0;j++,u+=du) {
            int q=off+(u>>16);
            if(!s.alpha||mask[q]>=248)out[j]=src[q];
            else if(mask[q]>=5)out[j]=mix(src[q],out[j],mask[q]);
        }
    }
}

static const Glyph &symbol(Font f,unsigned char c) {
    return glyphs[int(f)*95+(c<32||c>126?'?':c)-32];
}
void Canvas::glyph(Font f,int x,int baseline,const char *s,Color color) {
    for(;*s;s++) {
        const Glyph &g=symbol(f,*s);
        int x0=x+g.x,y0=baseline+g.y;
        const uint8_t *p=atlas+g.offset;
        for(int j=max(-y0,0);j<min(g.h,height-y0);j++)
            for(int i=max(-x0,0);i<min(g.w,width-x0);i++){
                int alpha=p[j*g.w+i];
                if(alpha>4) {
                    Color &pixel=fb[(y0+j)*width+(x0+i)];
                    pixel=mix(color,pixel,alpha);
                }
            }
        x+=g.advance;
    }
}
int Canvas::length(Font f,const char *s){
    int len=0;
    while(*s)len+=symbol(f,*s++).advance;
    return len;
}
void Canvas::button(int x,int y,int w,const char*text,Color c,Font f,int h) {
    pill(x,y+2,w,h,ink);
    pill(x,y,w,h-1,ink);
    pill(x+2,y+2,w-4,h-5,c,7);
    rect(x+9,y+4,w/3,1,white);
    center(f,x+w/2,y+h/2+(f==Small?4:5),text,ink);
}
}
