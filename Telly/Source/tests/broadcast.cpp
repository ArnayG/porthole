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
static void checkMetadata(){
    using port::Track;using port::titles::parseBlock;
    Track result;
    auto block=[&](std::string text){return parseBlock(text.data(),text.size(),result);};
    auto match=[&](const char *title,const char *artist){
        assert(!std::strcmp(result.title,title)&&!std::strcmp(result.artist,artist));
    };
    assert(block("StreamTitle='North Ferry - Moonlit Postcards';StreamUrl='https://example.invalid/';"));
    match("Moonlit Postcards","North Ferry");
    assert(!block("StreamUrl='https://example.invalid/';")&&!block("No Key;"));
    match("Moonlit Postcards","North Ferry");
    assert(block("  streamtitle = ' O'Neil &amp; Friends - New-York - 3 AM ';"));
    match("New-York - 3 AM","O'Neil & Friends");
    assert(block("StreamTitle=\"Daria \\\"DJ\\\" Gray - Left; Right\";"));
    match("Left; Right","Daria \"DJ\" Gray");
    assert(block("StreamTitle='Caf\xc3\xa9 \xe2\x80\x94 Na\xc3\xafve';"));
    match("Na\xefve","Caf\xe9");
    assert(block("StreamTitle='El Ni\xf1o - A\x96Z';"));match("A-Z","El Ni\xf1o");
    assert(block("StreamTitle='Summer, North - Remix';StreamArtist='J &amp; B';"));
    match("Summer, North - Remix","J & B");
    assert(block("Artist='Juli';Title='Midnight &#x26; Day';"));match("Midnight & Day","Juli");
    assert(block("StreamTitle='Now playing: Polar Coast - Last Ferry';"));match("Last Ferry","Polar Coast");
    assert(block("StreamTitle='Summer Radio Hour';"));match("Summer Radio Hour","");
    assert(block("StreamTitle='';StreamUrl='x';"));match("","");
    assert(block("StreamTitle='\\'Sleepy\\' - A\t  B';"));match("A B","'Sleepy'");
    assert(block("StreamTitle='https://example.invalid/ad';"));match("","");
    assert(!block("StreamTitle='unfinished"));
    assert(!block(std::string(4100,'a')));
    const std::string longLine="StreamTitle='"+std::string(119,'x')+" - "+std::string(3100,'y')+"';";
    assert(block(longLine)&&std::strlen(result.title)==128&&std::strlen(result.artist)==96);
    assert(!std::strcmp(result.title+125,"...")&&!std::strcmp(result.artist+93,"..."));

    // Run every possible split point through a full 4080-byte envelope,
    // a no-change frame and an explicit clear, with sentinel audio bytes.
    std::string body="StreamTitle='North Ferry - Moonlit Postcards';StreamUrl='offline';";
    std::string empty="StreamTitle='';";
    Bytes data;
    auto audio=[&](){data.insert(data.end(),{0x00,0xff,0x89});};
    audio();data.push_back(255);
    data.insert(data.end(),body.begin(),body.end());data.resize(4084,0);
    audio();data.push_back(0);audio();data.push_back(1);
    data.insert(data.end(),empty.begin(),empty.end());data.resize(4108,0);
    assert(empty.size()<=16);
    for(size_t cut=0;cut<=data.size();cut++){
        Icy strip;assert(strip.configure(3));
        Bytes tmp=data;Bytes decoded;bool seen=false;
        for(size_t pos=0;pos<tmp.size();){
            size_t n=std::min(size_t(1024),tmp.size()-pos);
            if(pos<cut)n=std::min(n,cut-pos);
            if(pos<4088)n=std::min(n,4088-pos);
            int kept=strip.strip(tmp.data()+pos,int(n),[](int,const Track&){});
            decoded.insert(decoded.end(),tmp.begin()+pos,tmp.begin()+pos+kept);
            pos+=n;
            if(pos==4088){
                assert(!std::strcmp(strip.next.artist,"North Ferry")&&!std::strcmp(strip.next.title,"Moonlit Postcards"));seen=true;
            }
        }
        assert(seen&&!strip.next.present());
        assert(decoded==Bytes({0,255,137,0,255,137,0,255,137}));
    }
    Titles titles;Track a{"One","A"},b{"Two","B"};
    assert(titles.post(3,52,a));assert(!titles.read(3,51,result));
    assert(titles.read(3,52,result)&&result==a);
    assert(titles.post(4,91,a)&&titles.post(5,107,b));
    assert(!titles.read(5,106,result)&&titles.read(5,108,result)&&result==b);
    assert(titles.post(5,UINT32_MAX-1,a)&&titles.post(5,2,b));
    assert(titles.read(5,0,result)&&result==a);assert(titles.read(5,2,result)&&result==b);
    titles.in=UINT32_MAX-3;titles.out=UINT32_MAX-3;
    for(unsigned i=0;i<Titles::slots;i++)assert(titles.post(2,101+i,a));
    assert(!titles.post(2,120,b));assert(!titles.read(0,0,result));
    assert(titles.post(12,200,b)&&titles.read(12,200,result)&&result==b);
    Stream lookahead(3);
    lookahead.schedule(UINT32_MAX-3,a);lookahead.schedule(4,b);
    lookahead.apply(UINT32_MAX-2);assert(lookahead.current==a);
    lookahead.apply(3);assert(lookahead.current==a);
    lookahead.apply(4);assert(lookahead.current==b);
    for(unsigned i=0;i<41;i++)lookahead.schedule(88+i,i%2?b:a);
    assert(lookahead.count==Stream::capacity);lookahead.apply(131);
    assert(!lookahead.count&&lookahead.current==a);
    std::mt19937 rand(20917);
    for(int i=0;i<6500;++i){
        std::string payload="StreamTitle='";
        for(int k=rand()%100;k>0;--k)payload+=char(rand());
        payload+="';";
        block(payload);assert(result.title[128]==0&&result.artist[96]==0);
    }
    std::puts("PASS max-length ICY across every byte split, quotes, UTF-8, legacy Latin, repeated and blank titles, malformed fields, timing and rollover.");
}
static void checkPipeline(const Bytes &src,const Samples &plain){
    const std::string one="StreamTitle='North Ferry - Moonlit Postcards';";
    const std::string two="StreamTitle='Juniper - Firefly Lane';";
    const std::string clear="StreamTitle='';";
    const int interval=int(src.size()/7);
    assert(interval>0);
    Bytes input;size_t n=0;
    for(auto v:src){
        if(n&&n%interval==0){
            const auto i=n/interval;
            auto raw=i==1?one:i==3?two:i==5?clear:std::string{};
            size_t blocks=(raw.size()+15)/16;
            input.push_back(uint8_t(blocks));input.insert(input.end(),raw.begin(),raw.end());
            input.resize(input.size()+16*blocks-raw.size(),0);
        }
        input.push_back(v);++n;
    }
    unsigned at[3]{};
    for(int fragment:{1,127,1024,2048}){
        Stream stream(321);assert(stream.icy.configure(interval));
        auto fifo=std::make_unique<Pipe>();int count=0,changes=0;unsigned heard=0;
        port::Track label{};std::string current;
        auto play=[&](){
            int16_t buf[quantum];
            assert(fifo->pull(321,buf));
            assert(heard+quantum<=plain.size());
            assert(!std::memcmp(buf,plain.data()+heard,sizeof buf));heard+=quantum;
            if(fifo->titles.read(321,fifo->out.load(),label)){
                const std::string title=label.title;
                if(current==title)return;
                if(changes==0)assert(title=="Moonlit Postcards"&&!std::strcmp(label.artist,"North Ferry"));
                if(changes==1)assert(title=="Firefly Lane"&&!std::strcmp(label.artist,"Juniper"));
                if(changes==2)assert(title.empty()&&!label.artist[0]);
                assert(changes<3);
                if(fragment==1)at[changes]=heard;
                else assert(at[changes]==heard);
                ++changes;current=title;
            }
        };
        auto add=[&](const Packet &p){
            if(!fifo->offer(p))return false;
            if(stream.announce){
                assert(fifo->titles.post(321,fifo->in.load(),stream.current));
                stream.announce=false;
            }
            if(++count>=int(Pipe::prefill))play();
            else assert(!fifo->titles.read(321,fifo->out.load(),label));
            return true;
        };
        Bytes bytes=input;
        for(size_t offset=0;offset<bytes.size();offset+=fragment)
            assert(stream.feed(bytes.data()+offset,int(std::min(size_t(fragment),bytes.size()-offset)),add));
        while(fifo->out.load()!=fifo->in.load())play();
        assert(changes==3&&heard==plain.size()&&current.empty());
    }
    std::puts("PASS two song changes and clear aligned to the playback buffer, PCM identical with and without metadata.");
}
int main(int argc,char **argv){
    assert(argc==5);
    auto src=bytes(argv[1]);
    const auto result=distill(src,0,1024);
    if(!std::strcmp(argv[3],"16000"))checkMetadata();
    checkPipeline(src,result);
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
