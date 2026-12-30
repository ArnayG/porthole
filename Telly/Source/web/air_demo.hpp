#pragma once
#include "radio_keyword.hpp"
#include "mixer.hpp"

// Desktop only. A local weather bulletin stands in for a live station.
// The second voice is a fixed synthetic user input to the real radio
// detector. The preview does not emulate the room or ESP-SR echo filter.
namespace demo {
struct OnAir {
    willow::Mixer station;
    unsigned episode=0;
    int quiet=0;
    telly::Extractor features{};
    telly::air::Keywords detector{};
    willow::Ima reader{};
    int tick=-1,awake=-1,stopped=-1;
    unsigned preset=0;
    bool listening()const{return awake>=0 && stopped<0 && tick>=awake && tick<awake+440;}
    explicit OnAir(const uint8_t *clips):station(clips){}
    void reset(){
        reader={};features.reset();detector.reset();
        episode=0;quiet=0;station.replace({});tick=awake=stopped=-1;preset=0;
    }
    void interrupt(){
        tick=0;awake=stopped=-1;reader={};features.reset();detector.reset();
    }
    void bulletin(const port::Tuner &dial,int16_t *radio){
        if(episode!=dial.session){
            episode=dial.session;quiet=0;station.replace({});preset=dial.selected;
        }
        if(!station.playing()&&quiet<=0){
            port::Phrase report;
            report.add(words::clock8);report.add(words::timeAM47);
            report.add(preset==0?words::snow:preset==1?words::cloudy:words::clear);
            report.add(preset==0?words::degrees30:preset==1?words::degrees44:words::degrees56);
            station.replace({report});
        }
        if(station.playing()){
            int16_t stereo[2*willow::frames];
            station.mix(stereo,9,false);
            for(int i=0;i<willow::frames;i++)radio[i]=stereo[2*i];
            quiet=115;
        }else --quiet;
    }
    void mix(port::World &w,willow::Mixer &mixer,int16_t *out,const uint8_t *speech,int bytes){
        constexpr int n=willow::frames;
        int16_t nearEnd[n]{},air[n]{};
        if(w.radio.wanted)bulletin(w.radio,air);
        if(tick>=0 && stopped<0 && (!w.voice || !w.radio.wanted))tick=-1;
        if(tick>=0){
            const int offset=(tick-145)*n;
            for(int i=0;i<n;i++){
                const int k=offset+i;
                if(k>=0 && k<bytes*2)nearEnd[i]=int16_t(reader.read(speech,k));
            }
            const auto word=detector.push(nearEnd,features,w.sensitivity);
            if(word==telly::air::Word::Name && awake<0){awake=tick;w.dirty=true;}
            if(stopped<0 && (word==telly::air::Word::Complete ||
               (word==telly::air::Word::Stop && listening() && tick-awake>=20))){
                w.command(port::Command::StopRadio);stopped=tick;w.dirty=true;
            }
            if(++tick>610)tick=-1;
        }
        mixer.mix(out,w.volume,w.rainEnd>w.now,w.radio.wanted?air:nullptr,
            w.hw.mic==port::Mic::Listening || listening(),w.radio.fade(w.now));
        for(int i=0;i<n;i++){
            int s=int(out[2*i])+int(nearEnd[i])*3/4;
            out[2*i]=out[2*i+1]=int16_t(port::clamp(s,-30000,30000));
        }
    }
};
}
