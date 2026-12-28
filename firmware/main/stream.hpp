#pragma once
#include <atomic>
#include <stdint.h>

namespace board {
// Single producer, single consumer. A published packet contains complete mono
// samples. Each side only advances its own position, including during a stop.
template<unsigned N> class Stream {
    static_assert((N & (N-1))==0 && N>0,"capacity must be a power of two");
    int16_t pcm[N]{};
    std::atomic<uint32_t> head{0},tail{0};
public:
    // Producer functions
    unsigned room() const {
        return N-(head.load(std::memory_order_relaxed)-tail.load(std::memory_order_acquire));
    }
    template<unsigned Channels>
    bool enqueue(const uint8_t* bytes, unsigned length){
        static_assert(Channels==1 || Channels==2);
        if(!bytes || !length || length%(2*Channels))return false;
        unsigned n=length/(2*Channels);
        if(n>room())return false;
        auto first=head.load(std::memory_order_relaxed);
        auto sample=[](const uint8_t* data){return int16_t(uint16_t(data[0])|(uint16_t(data[1])<<8));};
        for(unsigned i=0;i<n;i++,bytes+=2*Channels){
            int v=sample(bytes);
            if constexpr(Channels==2)v=(v+int(sample(bytes+2)))/2;
            pcm[(first+i)&(N-1)]=int16_t(v);
        }
        head.store(first+n,std::memory_order_release);
        return true;
    }
    // Consumer functions
    unsigned available() const {
        return head.load(std::memory_order_acquire)-tail.load(std::memory_order_relaxed);
    }
    unsigned pop(int16_t *dest,unsigned count){
        auto n=available(),first=tail.load(std::memory_order_relaxed);
        if(n>count)n=count;
        for(unsigned i=0;i<n;i++)dest[i]=pcm[(first+i)&(N-1)];
        tail.store(first+n,std::memory_order_release);
        return n;
    }
    void clear(){tail.store(head.load(std::memory_order_acquire),std::memory_order_release);}
};
}
