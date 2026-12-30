#pragma once
#include "radio_keyword.hpp"
#include "esp_aec.h"

namespace telly::air {
// Feed the post-mixer samples the DAC actually consumed. At RX completion
// the contemporaneous TX block may have just finished, or may be about to
// finish. Holding the near side back one block keeps the reference first.
struct alignas(16) Ear {
    static constexpr int block=160, maximum=512;
    alignas(16) int16_t mic[maximum]{},ref[maximum]{},clean[maximum]{};
    int16_t previous[block]{},pending[maximum+block]{};
    int used=0,left=0,size=0;
    aec_handle_t *handle=nullptr;
    Extractor mel{};
    Keywords model{};
    bool open(){
        handle=aec_create(16000,4,1,AEC_MODE_SR_LOW_COST);
        size=handle?aec_get_chunksize(handle):0;
        if(size>=block && size<=maximum)return true;
        if(handle)aec_destroy(handle);
        handle=nullptr;return false;
    }
    void reset(){
        used=left=0;
        std::memset(mic,0,sizeof mic);std::memset(ref,0,sizeof ref);
        std::memset(clean,0,sizeof clean);std::memset(previous,0,sizeof previous);
        std::memset(pending,0,sizeof pending);
        model.reset();mel.reset();
    }
    // One bounded queue consumer. Neither this nor inference runs in the
    // 10 ms codec writer. Drain all available slices before writing again.
    void write(const int16_t *nearEnd,const int16_t *reference){
        for(int i=0;i<block;i++){
            mic[used]=previous[i];previous[i]=nearEnd[i];ref[used++]=reference[i];
            if(used==size){
                aec_process(handle,mic,ref,clean);
                std::memcpy(pending+left,clean,size*sizeof(int16_t));
                left+=size;used=0;
            }
        }
    }
    bool pop(int16_t *pcm){
        if(left<block)return false;
        std::memcpy(pcm,pending,block*sizeof(int16_t));
        left-=block;
        std::memmove(pending,pending+block,left*sizeof(int16_t));
        return true;
    }
    Word classify(const int16_t *pcm,int sensitivity){
        return model.push(pcm,mel,sensitivity);
    }
};
}  // namespace telly::air
