// A test-side binding for byte-for-byte comparisons against Preview.html.
#include <cstdio>
#include <cassert>
#include <stdint.h>
#include "world.hpp"
extern "C" {
    void setup(int);
    uint8_t *assets();
    unsigned asset_bytes();
    void pointer(int,int,int);
    uint16_t *frame(unsigned,int,int,int);
    int read_state(int);
    int cue_samples();
    int atmosphere_samples();
    int16_t *effects();
}
int main(){
    FILE *f=fopen("firmware/main/atlas.bin","rb");
    assert(f && fread(assets(),1,asset_bytes(),f)==asset_bytes());
    fclose(f);setup(0);
    int ms,held,x,y;
    while(scanf("%d %d %d %d",&ms,&held,&x,&y)==4){
        if(held>=0)pointer(held,x,y);
        auto raw=frame(ms,25,67,1);
        assert(fwrite(raw,2,port::framePixels,stdout)==port::framePixels);
        int n=cue_samples();
        assert(fwrite(&n,4,1,stdout)==1);
        if(n)assert(fwrite(effects(),2,n,stdout)==size_t(n));
        n=atmosphere_samples();
        assert(fwrite(&n,4,1,stdout)==1);
        if(n)assert(fwrite(effects(),2,n,stdout)==size_t(n));
        for(int i=0;i<=12;i++){
            int value=read_state(i);assert(fwrite(&value,4,1,stdout)==1);
        }
    }
}
