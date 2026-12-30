#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>

// A small, local, speaker-dependent phrase matcher. It supplements WakeNet.
// 16 kHz input -> 20 ms log-mel slices -> 36 normalized spectral envelopes.
// Only the two envelopes can be saved. A profile is personal data, not a
// secure identity check. All scratch storage belongs to one recognition task.
namespace telly {
constexpr int channels=18,steps=36,fft=512,slice=320;
inline int bound(int a,int lo,int hi){return a<lo?lo:a>hi?hi:a;}
struct Frame {int8_t v[channels];};
struct Pattern {
    uint16_t duration=0;
    Frame frames[steps]{};
    bool valid()const{return duration>=14 && duration<=100;}
};
struct Profile {
    uint32_t magic=0;
    Pattern take[2]{};
    static constexpr uint32_t code=0x33594c54;
    bool valid()const{return magic==code&&take[0].valid()&&take[1].valid();}
};
static_assert(sizeof(Profile)<1500);
inline int discrepancy(const Frame &a,const Frame &b){
    int sum=0;
    for(int i=0;i<channels;i++){int d=int(a.v[i])-int(b.v[i]);sum+=d*d;}
    return sum;
}
// Banded dynamic time warping tolerates differences in speaking rate.
// Use both examples, including their consistency and the original durations.
inline int distance(const Pattern &a,const Pattern &b){
    if(!a.valid()||!b.valid())return 100000;
    constexpr int inf=90000000,band=6;
    int last[steps+1],next[steps+1];
    for(int i=1;i<=steps;i++)last[i]=inf;
    last[0]=0;
    for(int i=1;i<=steps;i++){
        next[0]=inf;
        for(int j=1;j<=steps;j++){
            if(i-j>band||j-i>band){next[j]=inf;continue;}
            int here=discrepancy(a.frames[i-1],b.frames[j-1]);
            int through=last[j-1],skip=(next[j-1]<last[j]?next[j-1]:last[j])+1900;
            next[j]=here+(through<skip?through:skip);
        }
        std::memcpy(last,next,sizeof last);
    }
    int change=100*(int(a.duration)-int(b.duration))/(int(a.duration)+int(b.duration));
    return last[steps]/(steps*channels)+change*change/2;
}
inline int score(const Profile&p,const Pattern&heard){
    if(!p.valid()||!heard.valid())return 100000;
    int a=distance(p.take[0],heard),b=distance(p.take[1],heard);
    return (a+b+(a<b?a:b))/3;
}
inline bool match(const Profile&p,const Pattern&heard,int sensitivity){
    constexpr int maximum[]={220,285,362};
    return score(p,heard)<=maximum[bound(sensitivity,0,2)];
}

class Extractor {
    float hann[slice]{},sines[fft/2]{},cosines[fft/2]{};
    unsigned short reverse[fft]{},edges[channels+2]{};
    float real[fft]{},imag[fft]{};
    int16_t samples[slice]{};
    Frame run[120]{},before[3]{};
    int used=0,count=0,quiet=0,voiced=0,head=0,leading=0;
    float floor=36;
    int settle=0;
    bool overflow=false;
    void spectrum(Frame& frame){
        // First-order pre-emphasis followed by a Hann-windowed real FFT.
        for(int i=0;i<fft;i++){
            real[reverse[i]]=i<slice?hann[i]*(samples[i]-.84f*(i?samples[i-1]:0)):0;
            imag[i]=0;
        }
        for(int n=2;n<=fft;n*=2){
            const int half=n/2;
            for(int k=0;k<fft;k+=n){
                for(int i=k,j=0;i<k+half;i++,j+=fft/n){
                    const int b=i+half;
                    const float v=cosines[j]*real[b]-sines[j]*imag[b];
                    const float h=cosines[j]*imag[b]+sines[j]*real[b];
                    real[b]=real[i]-v;imag[b]=imag[i]-h;
                    real[i]+=v;imag[i]+=h;
                }
            }
        }
        for(int i=0;i<fft/2;i++)real[i]=real[i]*real[i]+imag[i]*imag[i];
        float bands[channels]{},mean=0,maxPower=1;
        for(int b=0;b<channels;b++){
            const int left=edges[b],mid=edges[b+1],right=edges[b+2];
            float energy=0;
            for(int i=left;i<mid;i++)energy+=real[i]*(i-left)/(mid-left);
            for(int i=mid;i<right;i++)energy+=real[i]*(right-i)/(right-mid);
            bands[b]=energy/(right-left);
            if(maxPower<bands[b])maxPower=bands[b];
        }
        for(int b=0;b<channels;b++){
            bands[b]=logf(1000.f+maxPower*.00055f+bands[b]);
            mean+=bands[b];
        }
        mean/=channels;
        // A little frequency smoothing reduces dependence on pitch.
        float ss=0,smoothed[channels]{};
        for(int i=0;i<channels;i++){
            float y=.62f*bands[i]+.19f*(bands[i?i-1:0]+bands[i+1<channels?i+1:i])-mean;
            smoothed[i]=y;ss+=y*y;
        }
        const float k=37.f/sqrtf(.34f+ss/channels);
        for(int i=0;i<channels;i++)frame.v[i]=int8_t(bound(int(smoothed[i]*k),-108,108));
    }
    bool finish(Pattern &p){
        const int duration=count-quiet;
        if(overflow||duration<14||duration>100||voiced<9)return false;
        p.duration=uint16_t(duration);
        // Temporal interpolation. Keep a small lead-in, omit the trailing pause.
        const int lead=bound(leading-1,0,3);
        const int length=bound(duration-lead,2,count-lead);
        for(int i=0;i<steps;i++){
            const int pos=i*(length-1)*256/(steps-1);
            const int l=(pos>>8)+lead,h=bound(l+1,0,lead+length-1),mix=pos&255;
            for(int j=0;j<channels;j++){
                p.frames[i].v[j]=int8_t(((256-mix)*run[l].v[j]+mix*run[h].v[j])/256);
            }
        }
        // Partial cepstral mean normalization reduces enclosure coloration.
        for(int b=0;b<channels;b++){
            int sum=0;
            for(int i=0;i<steps;i++)sum+=p.frames[i].v[b];
            const int subtract=sum*3/(steps*5);
            for(int i=0;i<steps;i++)p.frames[i].v[b]=int8_t(bound(p.frames[i].v[b]-subtract,-117,117));
        }
        return true;
    }
public:
    Extractor(){
        for(int i=0;i<slice;i++)hann[i]=.5f-.5f*cosf(6.28318531f*i/(slice-1));
        for(int i=0;i<fft/2;i++){
            float t=-6.28318531f*i/fft;
            sines[i]=sinf(t);cosines[i]=cosf(t);
        }
        for(unsigned i=0;i<fft;i++){
            unsigned j=i,r=0;
            for(unsigned k=fft;k>1;k/=2){r=(r<<1)|(j&1);j>>=1;}
            reverse[i]=uint16_t(r);
        }
        for(int j=0;j<channels+2;j++){
            float hz=830.f*expf(logf(7750.f/830.f)*j/(channels+1))-700.f;
            edges[j]=uint16_t(.5f+hz*(fft/16000.f));
        }
    }
    void reset(){
        settle=0;used=count=quiet=voiced=head=leading=0;overflow=false;floor=36;
        std::memset(samples,0,sizeof samples);std::memset(real,0,sizeof real);
        std::memset(imag,0,sizeof imag);std::memset(run,0,sizeof run);std::memset(before,0,sizeof before);
    }
    // One 20 ms frame for the rolling radio detector. This instance
    // is separate from enrollment and never writes a personal profile.
    void feature(const int16_t *in,Frame &out){
        std::memcpy(samples,in,sizeof samples);
        spectrum(out);
    }
    // Exactly one 10 ms slice from the mono codec. No audio archive.
    bool push(const int16_t *in,Pattern &result){
        std::memcpy(samples+used,in,sizeof(int16_t)*(slice/2));
        used+=slice/2;
        if(used<slice)return false;
        used=0;
        int energy=0;
        for(int16_t x:samples)energy+=x<0?-int(x):int(x);
        const float level=float(energy)/slice;
        if(settle<6){floor+=.55f*(level-floor);settle++;return false;}
        const bool loud=level>floor*2.45f+15 && level>54;
        if(!count&&!loud){
            floor+=.13f*(level-floor);
            if(floor<12)floor=12;
        }
        if(!count&&!loud){
            spectrum(before[head]);head=(head+1)%3;if(leading<3)++leading;
            return false;
        }
        if(!count)for(int i=0;i<leading;i++)run[count++]=before[(head+3-leading+i)%3];
        if(count<120)spectrum(run[count++]);
        else{
            overflow=true;
            // Let an increase in steady background noise re-establish a
            // baseline. A continuous fan must not lock out future phrases.
            if(level>floor)floor+=.018f*(level-floor);
        }
        if(loud){quiet=0;if(voiced<200)voiced++;}
        else quiet++;
        if(quiet<13)return false;
        const bool ready=finish(result);
        if(overflow)floor=65;
        count=quiet=voiced=head=leading=0;overflow=false;
        return ready;
    }
};

// Fast attenuation for close speech, slow gain recovery for soft speech.
// The local message recorder receives the original high-passed audio.
struct Gain {
    int envelope=6000;
    void apply(int16_t *s,int n,int sensitivity){
        if(!sensitivity)return;
        int peak=0;
        for(int i=0;i<n;i++){int v=s[i];if(v<0)v=-v;if(v>peak)peak=v;}
        envelope-=envelope/38;
        if(peak>envelope)envelope=peak;
        int factor=bound(16384*256/(envelope+1),256,sensitivity==1?1152:1792);
        for(int i=0;i<n;i++)s[i]=int16_t(bound(int(s[i])*factor/256,-32767,32767));
    }
};
}
