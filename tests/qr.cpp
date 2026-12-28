#include "wifi_codes.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
    port::Hardware h;
    std::strcpy(h.key,"TEST2345UK");
    for(int i=0;i<100;i++){
        std::snprintf(h.ssid,sizeof h.ssid,"Porthole-%04X",i*659);
        assert(board::setupCodes(h));
        assert(h.codes[0].size==29 && h.codes[1].size==25);
        for(const auto &code:h.codes){
            assert((code.rows[0]&127)==127);
            assert((code.rows[code.size-1]&127)==127);
        }
    }
    puts("Pairing · 100 Wi-Fi and phone player QR pairs fit in the LCD window");
}
