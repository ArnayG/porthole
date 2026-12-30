// Reuse the production mel frontend during offline fitting and checks.
#include "wake_pattern.hpp"
extern "C" void features(const int16_t *in,telly::Frame *out,int length){
    static telly::Extractor mel;
    for(int i=0;i<length;i++)mel.feature(in+telly::slice*i,out[i]);
}
