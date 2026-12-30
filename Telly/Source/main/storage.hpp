#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <cstring>
namespace willow {
// Two independent slots. The data and checksum are committed before the
// header, so a power loss during a replacement never invalidates both slots.
constexpr unsigned sampleRate=16000,limit=20*sampleRate,slotSize=1<<20;
struct Header {uint32_t magic,version,sequence,samples,crc,headerCRC;};
constexpr uint32_t signature=0x57494C33;
inline uint32_t sum(const void *p,unsigned size,uint32_t crc=0){
    const auto *src=static_cast<const uint8_t*>(p);crc=~crc;
    for(unsigned n=0;n<size;n++){
        crc^=src[n];
        for(int i=0;i<8;i++)crc=(crc>>1)^((0u-(crc&1u))&0xedb88320u);
    }
    return ~crc;
}
inline bool headerOk(const Header &h){
    return h.magic==signature && h.version==1 && h.samples<=limit && h.samples>=sampleRate/2 &&
           h.headerCRC==sum(&h,offsetof(Header,headerCRC));
}
template<class Flash>
class Archive {
    Flash f;
    int slot=-1;
    Header chosen{};
    static constexpr unsigned block=4096;
    bool read(int i,Header h,int16_t *pcm){
        if(!headerOk(h))return false;
        return f.read(slotSize*i+block,pcm,h.samples*2)&&sum(pcm,h.samples*2)==h.crc;
    }
public:
    explicit Archive(Flash flash):f(flash){}
    unsigned count()const{return slot>=0?chosen.samples:0;}
    bool load(int16_t *pcm){
        slot=-1;
        Header h[2]{};
        if(!f.read(0,&h[0],sizeof(Header))||!f.read(slotSize,&h[1],sizeof(Header)))return false;
        const int first=headerOk(h[1])&&(!headerOk(h[0])||int32_t(h[1].sequence-h[0].sequence)>0)?1:0;
        for(int i:{first,1-first}){
            if(read(i,h[i],pcm)){slot=i;chosen=h[i];break;}
        }
        return true;
    }
    bool save(const int16_t *pcm,unsigned n,void *workspace){
        if(n<sampleRate/2||n>limit||!workspace)return false;
        const int next=slot==0?1:0;
        const unsigned base=next*slotSize;
        Header h{signature,1,chosen.sequence+1,n,sum(pcm,n*2),0};
        h.headerCRC=sum(&h,offsetof(Header,headerCRC));
        if(!f.erase(base,slotSize))return false;
        uint32_t crc=0;
        for(unsigned off=0;off<n*2;off+=block){
            const auto len=n*2-off<block?n*2-off:block;
            std::memcpy(workspace,reinterpret_cast<const uint8_t*>(pcm)+off,len);
            if(!f.write(base+block+off,workspace,len)||!f.read(base+block+off,workspace,len))return false;
            crc=sum(workspace,len,crc);
        }
        Header verify{};
        if(crc!=h.crc||!f.write(base,&h,sizeof h)||!f.read(base,&verify,sizeof h)||
           std::memcmp(&verify,&h,sizeof h)!=0)return false;
        chosen=h;slot=next;
        return true;
    }
    bool erase(){
        // Remove the older revision first. Interrupted deletion may leave
        // the current note or no note, but will never restore an old one.
        const unsigned older=slot==0?slotSize:0u;
        if(!f.erase(older,slotSize)||!f.erase(slotSize-older,slotSize))return false;
        chosen={};slot=-1;return true;
    }
};
}

