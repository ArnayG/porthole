#include "stream_audio.hpp"
#include "mixer.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <random>
#include <vector>
using namespace broadcast;
using Samples=std::vector<int16_t>;
using Bytes=std::vector<uint8_t>;
Bytes bytes(const char *name){
    std::ifstream f(name,std::ios::binary);assert(f);
    return Bytes(std::istreambuf_iterator<char>(f),{});
}
Samples distill(const Bytes &data,int interval,int slice){
    Stream stream(91);
    assert(stream.icy.configure(interval));
    Samples result;
    auto write=[&](const Packet &b){
        assert(b.tag==91);
        result.insert(result.end(),b.pcm,b.pcm+quantum);return true;
    };
    size_t at=0;
    while(at<data.size()){
        uint8_t chunk[2048];
        size_t n=std::min(data.size()-at,size_t(slice));
        std::memcpy(chunk,data.data()+at,n);
        assert(stream.feed(chunk,int(n),write));at+=n;
    }
    assert(stream.frames>20);
    return result;
}
int main(int argc,char **argv){
    assert(argc==5);
    auto src=bytes(argv[1]);
    const auto result=distill(src,0,1024);
    assert(distill(src,0,131)==result&&distill(src,0,2048)==result);
    Bytes icy;
    for(size_t i=0;i<src.size();++i){
        if(i&&i%127==0){
            bool text=i%2;
            icy.push_back(text);
            if(text)icy.insert(icy.end(),16,13);
        }
        icy.push_back(src[i]);
    }
    assert(distill(icy,127,31)==result);
    auto bits=bytes(argv[2]);
    std::vector<int16_t> native(bits.size()/2);
    std::memcpy(native.data(),bits.data(),bits.size());
    int rate=std::atoi(argv[3]),channels=std::atoi(argv[4]);
    Downmix d;
    Samples ref;
    auto add=[&](const Packet &p){ref.insert(ref.end(),p.pcm,p.pcm+quantum);return true;};
    auto frames=native.size()/channels;
    for(size_t i=0;i<frames;i+=217){
        assert(d.convert(native.data()+channels*i,int(std::min(size_t(217),frames-i)),channels,rate,add));
    }
    assert(ref.size()==(frames*sampleRate/rate/quantum)*quantum);
    assert(!result.empty()&&result.size()<=ref.size()&&ref.size()-result.size()<size_t(sampleRate)*2);
    double signal=0,error=0;
    for(size_t i=0;i<result.size();i++){
        int s=ref[i],diff=s-result[i];signal+=double(s)*s;error+=double(diff)*diff;
    }
    auto snr=10*std::log10(signal/(error+1));
    std::printf("PASS MP3 %d Hz, %d channel(s), %zu samples, %.1f dB vs FFmpeg, ICY and fragmented input.\n",rate,channels,result.size(),snr);
    assert(snr>42);
    auto fifo=std::make_unique<Pipe>();
    int16_t out[quantum]{};Packet b{};b.tag=1;b.pcm[0]=12050;
    for(unsigned i=0;i<Pipe::prefill-1;i++)assert(fifo->offer(b));
    assert(!fifo->pull(1,out));
    assert(fifo->offer(b)&&fifo->pull(1,out)&&out[0]==12050);
    b.tag=2;b.pcm[0]=-2145;
    for(unsigned i=0;i<Pipe::prefill;i++)assert(fifo->offer(b));
    for(unsigned i=0;i<Pipe::prefill;i++)assert(fifo->pull(2,out)&&out[0]==-2145);
    assert(!fifo->pull(2,out));
    for(unsigned i=0;i<Pipe::slots;i++)assert(fifo->offer(b));
    assert(!fifo->offer(b));assert(!fifo->pull(0,out));
    assert(!fifo->pull(2,out));
    fifo->in=0xfffffff8u;fifo->out=0xfffffff8u;
    for(unsigned i=0;i<Pipe::prefill;i++)assert(fifo->offer(b));
    assert(fifo->pull(2,out)&&out[0]==-2145);
    auto clips=bytes("main/words.bin");
    willow::Mixer mix(clips.data());
    int16_t output[quantum*2];int peak=0;
    for(unsigned i=0;i+quantum<result.size();i+=quantum){
        mix.mix(output,7,false,result.data()+i);
        assert(!mix.playing()&&mix.mouth()<0);
        for(int j=0;j<quantum;++j){
            assert(output[2*j]==output[2*j+1]);
            peak=std::max(peak,std::abs(int(output[2*j])));
        }
    }
    assert(peak>1700);
    for(int i=0;i<3;i++)mix.mix(output,0,false,result.data());
    for(auto s:output)assert(s==0);
    Stream invalid(2);uint8_t garbage[1024]{};
    assert(!invalid.icy.configure(-1)&&!invalid.icy.configure(1<<25));
    bool accepted=true;
    for(int i=0;i<25&&accepted;++i)accepted=invalid.feed(garbage,1024,add);
    assert(!accepted);
    std::puts("PASS prefill, backpressure, immediate retune, stop, underrun, rollover, mixer output, silent mouth, mute and rejection of nonaudio.");
}
