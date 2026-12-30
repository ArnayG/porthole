#include "mixer.hpp"
#include "storage.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
using namespace willow;
namespace {
struct Media {
    std::vector<uint8_t> image;
    int cut=-1;
    int ops=0;
    bool interrupted=false;
    unsigned before(unsigned n){
        if(interrupted)return 0;
        if(++ops==cut){interrupted=true;return n/2;}
        return n;
    }
};
struct Flash {
    Media *media;
    bool read(unsigned off,void *dst,unsigned n){
        assert(off+n<=media->image.size());
        std::memcpy(dst,media->image.data()+off,n);
        return true;
    }
    bool write(unsigned off,const void *src,unsigned n){
        assert(off+n<=media->image.size() && n<=4096);
        const unsigned count=media->before(n);
        for(unsigned i=0;i<count;i++){
            assert(media->image[off+i]==0xff);
            media->image[off+i]&=static_cast<const uint8_t*>(src)[i];
        }
        return count==n;
    }
    bool erase(unsigned off,unsigned n){
        assert(off%4096==0 && n%4096==0 && off+n<=media->image.size());
        // Model interruption of each individual erase sector.
        for(unsigned i=0;i<n;i+=4096){
            unsigned count=media->before(4096);
            std::memset(media->image.data()+off+i,0xff,count);
            if(count!=4096)return false;
        }
        return true;
    }
};
using Storage=Archive<Flash>;
int16_t oldNote[limit],newNote[limit],out[limit];
uint8_t page[4096];
void checkStorage(){
    for(unsigned i=0;i<limit;i++){oldNote[i]=int16_t(1+i%30000);newNote[i]=-oldNote[i];}
    assert(sum("123456789",9)==0xcbf43926u);
    Media base{std::vector<uint8_t>(2*slotSize,255)};
    Storage initial{Flash{&base}};
    assert(initial.load(out) && initial.count()==0);
    assert(!initial.save(oldNote,sampleRate/2-1,page));
    assert(!initial.save(oldNote,limit+1,page));
    assert(initial.save(newNote,sampleRate/2,page));
    assert(initial.save(oldNote,16000,page));
    assert(initial.count()==16000);
    const auto prior=base.image;
    base.ops=0;
    assert(initial.save(newNote,limit,page));
    const int total=base.ops;
    assert(initial.load(out) && initial.count()==limit && std::equal(out,out+limit,newNote));
    for(int cut=1;cut<=total;cut++){
        Media test{prior,cut};
        Storage a{Flash{&test}};
        assert(a.load(out) && a.count()==sampleRate && std::equal(out,out+sampleRate,oldNote));
        assert(!a.save(newNote,limit,page) && test.interrupted);
        Storage cold{Flash{&test}};
        assert(cold.load(out) && cold.count()==sampleRate && std::equal(out,out+sampleRate,oldNote));
    }
    // Corrupt either the new header or its payload. The previous slot must win.
    for(unsigned off: {0u,4u,8u,12u,16u,20u,4096u,4096+limit*2-1}){
        base.image[off]^=0x04;
        assert(initial.load(out) && initial.count()==sampleRate && std::equal(out,out+sampleRate,oldNote));
        base.image[off]^=0x04;
    }
    assert(initial.load(out) && initial.count()==limit);
    // Try every sector of both erase orders. An interrupted erase must
    // never bring an older, replaced message back to the screen.
    unsigned deletions=0;
    for(const auto *src:{&prior,static_cast<const std::vector<uint8_t>*>(&base.image)}){
        const auto size=src==&prior?sampleRate:limit;
        const auto samples=src==&prior?oldNote:newNote;
        for(int cut=1;cut<=int(2*slotSize/4096);cut++){
            Media test{*src,cut};
            Storage a{Flash{&test}};
            assert(a.load(out) && a.count()==size);
            assert(!a.erase() && test.interrupted);
            Storage cold{Flash{&test}};
            assert(cold.load(out));
            assert(cold.count()==0||(cold.count()==size && std::equal(out,out+size,samples)));
            ++deletions;
        }
    }
    std::printf("PASS %u interrupted deletions, no previous note became current\n",deletions);
    assert(initial.erase() && initial.count()==0);
    Storage cold{Flash{&base}};
    assert(cold.load(out) && cold.count()==0);
    assert(std::all_of(base.image.begin(),base.image.end(),[](uint8_t b){return b==255;}));
    std::printf("PASS %d interrupted replacements, 8 checksum corruptions, complete save/reload and erase\n",total);
}
void checkMixer(){
    std::vector<uint8_t> bytes(words::bytes);
    auto *f=std::fopen("main/words.bin","rb");assert(f);
    assert(std::fread(bytes.data(),1,bytes.size(),f)==bytes.size());assert(std::fgetc(f)==EOF);std::fclose(f);
    Mixer mix(bytes.data());
    int16_t stereo[frames*2]{},mono[frames]{};
    auto block=[&](int volume,bool rain){
        mix.mix(stereo,volume,rain);
        int power=0;
        for(int i=0;i<frames;i++){
            assert(stereo[i*2]==stereo[i*2+1] && std::abs(stereo[2*i])<=30000);
            power+=std::abs(stereo[i*2]);
        }
        return power;
    };
    for(int n=0;n<int(words::count);++n){
        auto span=words::table[n];assert(span.length>0 && span.offset+span.length<=words::bytes);
        Playback p;p.phrase.add(words::Word(n));mix.replace(p);
        int guard=0,nonzero=0;
        while(mix.playing()){nonzero+=block(8,false)>0;assert(++guard<1000);}
        assert(nonzero>=2);
    }
    mix.replace({{},newNote,int(limit)});
    for(int i=0;i<2000;i++)assert(block(10,false)>0);
    assert(!mix.playing());
    for(int i=0;i<1500;i++)block(10,true);
    assert(mix.raining() && block(10,true)>0);
    for(int i=0;i<5;i++)block(0,true);
    assert(!block(0,true));
    for(int i=0;i<60;i++)block(5,false);
    assert(!mix.raining() && block(5,false)==0);
    for(int i=0;i<frames;i++)mono[i]=16000;
    for(int j=0;j<40;j++)mix.mix(stereo,10,false,mono);
    const int full=stereo[318];assert(full==12000);
    for(int j=0;j<3;j++)mix.mix(stereo,10,false,mono,true);
    assert(stereo[318]<=full/10);
    for(int j=0;j<40;j++){
        const int before=stereo[318];mix.mix(stereo,10,false,mono);
        assert(stereo[318]>=before&&stereo[318]-before<=314);
    }
    assert(stereo[318]==full&&mix.mouth()==-1);
    for(int t=256;t>=0;--t){
        mix.mix(stereo,10,false,mono,false,t);
        assert(stereo[318]==full*t/256);
    }
    std::puts("PASS radio duck, smooth recovery and sleep fade to zero, independent mouth and volume.");
    for(int ch=0;ch<=1;ch++){
        InputFilter input;
        std::memset(stereo,0,sizeof stereo);
        for(int i=0;i<frames;i++)stereo[i*2+ch]=i%2?10000:-10000;
        assert(input.convert(stereo,mono)>9200);
        for(int i=0;i<frames;i++)stereo[i*2+ch]=16000;
        for(int i=0;i<30;i++)input.convert(stereo,mono);
        assert(input.convert(stereo,mono)<4);
    }
    // Inspect a wrap of the actual on-device rain decoder at 16 kHz.
    assert(words::ambient.offset+words::ambient.length==words::bytes);
    Mixer ambience(bytes.data());
    for(unsigned i=0;i<2*words::ambient.length/frames+100;++i)assert((block(8,true)>0||!i));
    std::printf("PASS all %u speech clips, stereo output, 20 s playback, local rain, mute and synthetic channel tests\n",unsigned(words::count));
}
}
int main(){checkStorage();checkMixer();}
