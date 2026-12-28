#pragma once
#include "world.hpp"
#include "qr/qrcodegen.h"
#include <cstdio>

namespace board {
inline bool encodeCode(port::Code &output,const char *text){
    uint8_t tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(3)];
    uint8_t qr[sizeof tmp];
    output={};
    if(!qrcodegen_encodeText(text,tmp,qr,qrcodegen_Ecc_MEDIUM,1,3,qrcodegen_Mask_AUTO,true))
        return false;
    int n=qrcodegen_getSize(qr);
    if(n<21 || n>29)return false;
    output.size=n;
    for(int y=0;y<n;y++)
        for(int x=0;x<n;x++)if(qrcodegen_getModule(qr,x,y))output.rows[y]|=1u<<x;
    return true;
}
inline bool setupCodes(port::Hardware &hw){
    // SSID and key use a restricted alphabet without Wi-Fi escape characters.
    char name[64];
    snprintf(name,sizeof name,"WIFI:T:WPA;S:%s;P:%s;;",hw.ssid,hw.key);
    return encodeCode(hw.codes[0],name) && encodeCode(hw.codes[1],"http://192.168.4.1");
}
}
