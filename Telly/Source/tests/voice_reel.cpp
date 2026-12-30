// Offline audition reel. No device I/O.
#include "paint.cpp"
#include "mixer.hpp"
#include <vector>
#include <fstream>
#include <cassert>
#include <string>
#include <iterator>
using namespace port;
std::vector<uint8_t> bytes(std::string file){
    std::ifstream f(file,std::ios::binary);assert(f.good());
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(f),{});
}
int main(){
    auto art=bytes("main/art.bin");assert(art.size()==atlas::bytes);
    Color pixels[framePixels];World w;Canvas c{w,art.data(),pixels};
    const char* names[]={"Cubby","Kit","Sunny","Roo","Tuck"};
    const char* mood[]={"Warm and playful","Soft and sleepy","Tiny and bright","A little British","Calm and gentle"};
    const std::string root="checks/voices/";
    auto out=std::fopen("checks/voices/voices.pcm","wb");assert(out);
    for(int i=0;i<5;++i){
        const auto data=bytes(root+names[i]+".ima"),wav=bytes(root+names[i]+".wav");
        std::vector<short> pcm;
        willow::Ima decoder{};
        for(unsigned k=0;k<data.size()*2;k++){
            const short val=decoder.read(data.data(),k);
            short ref;std::memcpy(&ref,&wav[44+k*2],2);assert(val==ref);
            pcm.push_back(val);
        }
        int last=pcm.size();
        int n=100;assert(last==80000);pcm.resize(800*n);
        std::fwrite(pcm.data(),2,pcm.size(),out);
        int jaw=0;int wave[16]={};
        for(int j=0;j<n;++j){
            int peak=0;int audible=0;
            for(int chunk=0;chunk<5;chunk++){
                int e=0;
                for(int k=0;k<160;k++)e+=std::abs(int(pcm[j*800+chunk*160+k]));
                jaw=port::max(port::clamp((e/160-130)/42,0,100),jaw-13);
                peak=port::max(jaw,peak);audible+=jaw;
            }
            w.now+=50;w.hw.speech=peak;
            c.image(Image::evening,0,0);
            for(int k=0;k<27;k++){
                int x=(k*147+int(14*motion::swing(w.now,3100,k*107)))%480;
                int y=(k*157+w.now/(22+k%3*10))%212;
                c.dot(x,y,milk,249);c.dot(x+1,y,milk,221);c.dot(x,y+1,milk,234);
            }
            c.image(Image::sill,0,214);
            const bool end=j*800>last-4000;
            c.cub(end?Story::Cuddle:Story::Speak,end?1200+j*4:j*50,129,108,1,true);
            c.box(248,32,216,151,navy,22);
            char label[28];std::snprintf(label,sizeof label,"VOICE   %d  /  5",i+1);
            c.text(356,64,label,Font::label,gold,true,188);
            c.text(356,113,names[i],Font::big,milk,true,194);
            c.text(356,147,mood[i],Font::body,mint,true,203);
            c.box(0,240,480,80,navy);
            for(int k=0;k<15;k++)wave[k]=wave[k+1];
            wave[15]=audible/15;
            for(int k=0;k<16;k++){
                int h=3+wave[k];c.box(17+k*8,277-h/2,5,h,gold,2);
            }
            c.text(306,282,"Five more minutes?",Font::title,milk,true,302);
            for(int k=0;k<5;k++){
                c.box(18+90*k,306,84,5,dark,2);
                if(k<=i)c.box(18+90*k,306,k<i?84:84*(j+1)/n,5,gold,2);
            }
            assert(std::fwrite(pixels,2,framePixels,stdout)==framePixels);
        }
    }
    std::fclose(out);
}
