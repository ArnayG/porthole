#include <cstdio>
#include <cstdlib>
#include "paint.hpp"
#include "wifi_codes.hpp"
#include <cstring>
using namespace port;
alignas(16) static uint8_t atlas[pictures::size];
alignas(16) static Color fb[framePixels];

int main(){
    FILE *f=fopen("firmware/main/atlas.bin","rb");
    if(!f||fread(atlas,1,sizeof atlas,f)!=sizeof atlas)return 1;
    fclose(f);
    World w;
    w.hw.touch=w.hw.codec=true;w.hw.simulator=true;
    w.hw.flashMB=16;w.hw.ramMB=8;w.hw.fps=30;
    auto picture=[&](const char*name){
        paint(w,Canvas(atlas,fb));
        char path[100];snprintf(path,sizeof path,".build/art/%s.ppm",name);
        FILE *p=fopen(path,"wb");
        if(!p)std::abort();
        fprintf(p,"P6\n480 320\n255\n");
        for(uint16_t v:fb){
            fputc((v>>11)*255/31,p);fputc(((v>>5)&63)*255/63,p);fputc((v&31)*255/31,p);
        }
        fclose(p);
    };
    w.advance(100);picture("orbit-lcd");w.touch(true,240,136);w.touch(false,240,136);
    for(int i=0;i<6;i++)w.advance(100);
    picture("hello");w.home();w.toggleScene();picture("sky-lcd");w.toggleScene();
    w.book().found=15;
    w.change(View::Log);picture("log");
    for(int s=0;s<2;s++){
        for(int i=0;i<4;i++){w.inspect(i);char n[]="note0";n[4]+=s*4+i;picture(n);}
        w.toggleScene();
    }
    w.change(View::Settings);picture("options");w.change(View::Sound);picture("sound");
    w.change(View::Games);picture("games");w.change(View::Brief);picture("brief");
    w.start(Game::Chase);for(int i=0;i<37;i++)w.advance(100);picture("catch");
    w.start(Game::Echo);for(int i=0;i<7;i++)w.advance(100);picture("echo");
    w.start(Game::Ring);picture("ring");w.end(true);picture("complete");
    w.change(View::Diagnostic);picture("board");w.hw.simulator=false;w.hw.live=Route::Wifi;
    std::strcpy(w.hw.ssid,"Porthole-1234");
    std::strcpy(w.hw.key,"TEST2345UK");
    if(!board::setupCodes(w.hw))return 2;
    w.requested=Route::Wifi;w.change(View::Wireless);picture("wifi");
    w.hw.connected=true;picture("link");w.hw.connected=false;
    w.requested=w.hw.live=Route::USB;w.change(View::Cable);picture("usb");
}
