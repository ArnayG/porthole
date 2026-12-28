// Emit the device framebuffer directly for silent preview movies.
#include "paint.hpp"
#include <cstdio>
#include <cstring>
using namespace port;
alignas(16) static uint8_t atlas[pictures::size];
alignas(16) static Color fb[framePixels];
int main(int argc,char **argv){
    if(argc!=2 || (strcmp(argv[1],"orbit")&&strcmp(argv[1],"flight")))return 2;
    FILE *f=fopen("firmware/main/atlas.bin","rb");
    if(!f||fread(atlas,1,sizeof atlas,f)!=sizeof atlas)return 1;
    fclose(f);
    World w;
    if(!strcmp(argv[1],"flight"))w.toggleScene();
    for(unsigned t=0;t<20400;t+=40){
        paint(w,Canvas(atlas,fb));
        if(fwrite(fb,sizeof fb,1,stdout)!=1)return 3;
        w.advance(40);
    }
    return 0;
}
