#include "world.hpp"
#include "atlas.hpp"
#include "pose.hpp"
#include "registration.hpp"
#include <cstdio>
#include <cstring>
#include <ctime>
#include <initializer_list>

namespace port {
namespace {
using atlas::Font;using atlas::Image;using P=Page;using A=Action;
constexpr Color rgb(unsigned c){return Color(((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&31));}
constexpr Color navy=rgb(0x142e47),pine=rgb(0x10483f),paper=rgb(0xfff2d5),milk=rgb(0xfff9ea),
  blue=rgb(0xe1f0ec),mint=rgb(0xbfddd5),gold=rgb(0xffdc84),orange=rgb(0xf4d396),
  rust=rgb(0x9e3529),night=rgb(0x0f233a),dark=rgb(0x244559),leaf=rgb(0x28736a);
Color blend(Color bg,Color fg,unsigned a){
    if(a==255)return fg;
    if(!a)return bg;
    unsigned b=255-a;
    return Color((((fg>>11)*a+(bg>>11)*b+127)/255)<<11|
              ((((fg>>5)&63)*a+((bg>>5)&63)*b+127)/255)<<5|
              (((fg&31)*a+(bg&31)*b+127)/255));
}
struct Canvas {
    World &w;const uint8_t *art;Color *out;
    void box(int x,int y,int dx,int dy,Color c,int r=0){
        if(dx<=0||dy<=0)return;
        r=min(r,min(dx,dy)/2);
        for(int j=max(0,y);j<min(height,y+dy);j++){
            int z=r-min(j-y,y+dy-1-j),margin=0;
            if(z>0)while((r-margin)*(r-margin)+z*z>r*r)margin++;
            for(int i=max(0,x+margin);i<min(width,x+dx-margin);i++)out[j*width+i]=c;
        }
    }
    void dot(int x,int y,Color c,unsigned a){
        if(unsigned(x)<width && unsigned(y)<height && a){
            auto &bg=out[y*width+x];bg=blend(bg,c,a);
        }
    }
    void image(Image which,int x,int y){
        auto &d=atlas::images[which];
        const auto *src=reinterpret_cast<const Color*>(art+d.rgb);
        if(x==0&&y>=0&&!d.mask&&d.width==width&&unsigned(y)+d.height<=height){
            std::memcpy(out+width*y,src,width*d.height*2);return;
        }
        unsigned k=0;
        for(unsigned j=0;j<d.height;j++)for(unsigned i=0;i<d.width;i++,k++)
            dot(x+int(i),y+int(j),src[k],d.mask?art[d.mask+k]:255);
    }
    const atlas::Letter &letter(char ch,Font f){
        unsigned code=unsigned(uint8_t(ch));return atlas::glyphs[95*f+(code>=32&&code<=126?code:63)-32];
    }
    int size(const char *s,Font f){
        int n=0;for(;*s;s++)n+=letter(*s,f).advance;
        return n;
    }
    void text(int x,int baseline,const char *s,Font f,Color c,bool center=true,int bound=478){
        while(f>Font::hint&&f!=Font::digits&&size(s,f)>bound)f=Font(int(f)-1);
        int start=center?x-min(bound,size(s,f))/2:x;
        int at=start;
        for(;*s;s++){
            auto &g=letter(*s,f);if(at+g.advance>start+bound)break;
            for(int b=0;b<g.h;b++)for(int a=0;a<g.w;a++)dot(at+a+g.x,baseline+b+g.y,c,art[g.offset+b*g.w+a]);
            at+=g.advance;
        }
    }
    void hit(A event,int x,int y,int dx,int dy){
        if(w.targets<64)w.buttons[w.targets++]={event,x,y,dx,dy};
    }
    void button(A event,int x,int y,int dx,int dy,const char *s,Color bg=mint,Color c=navy,Font f=Font::body){
        box(x,y,dx,dy,bg,min(14,dy/3));
        text(x+dx/2,y+dy/2+(f==Font::label?6:7),s,f,c,true,dx-10);
        hit(event,x,y,dx,dy);
    }
    void head(const char *s,Color color=navy,bool back=true){
        if(back)button(A::Back,9,8,68,45,"Back",color==gold?dark:milk,color,Font::label);
        text(240,38,s,Font::title,color,true,307);
    }
    void pair(A a,const char *s,A b,const char *t,Color ac=mint,Color bc=pine){
        button(a,13,251,204,57,s,ac,navy);
        button(b,227,251,240,57,t,bc,milk);
    }
    void date(int x,int y,Color c){
        if(w.manualAt>=0){text(x,y,"Local time",Font::body,c);return;}
        if(!w.hw.epoch){text(x,y,"Pine TV",Font::title,c);return;}
        time_t epoch=w.localEpoch();
        std::tm d{};gmtime_r(&epoch,&d);
        char buf[28]{};std::strftime(buf,sizeof buf,"%a, %b %d",&d);
        if(w.autoZone&&!w.hw.weather.havePlace)std::strcat(buf," PT");
        text(x,y,buf,Font::body,c);
    }
    void clock(int x,int y,Color c,int t){
        if(t<0){button(A::Clock,x-106,y-55,212,56,"Set time",pine,milk,Font::title);return;}
        char time[14]{};std::snprintf(time,sizeof time,"%d:%02d",t/60%12?t/60%12:12,t%60);
        int total=size(time,Font::digits);
        text(x-18,y,time,Font::digits,c);
        text(x+total/2+4,y,t<720?"AM":"PM",Font::label,c);
    }
    #include "cub_paint.inc"
    #include "window.inc"
    #include "room.inc"
    void exactTimer(){
        box(0,0,480,320,paper);head("Set a timer");
        button(A::ClearTimer,383,8,88,45,"Clear",mint,pine,Font::label);
        const char *units[]={"hr","min","sec"};
        for(int i=0;i<3;i++){
            int x=13+154*i;
            const bool active=w.part==i;
            char textValue[18];std::snprintf(textValue,sizeof textValue,"%02d %s",w.timerParts[i],units[i]);
            button(A(int(A::TimerHours)+i),x,61,146,62,textValue,active?gold:milk,navy,Font::title);
            if(active)box(x+26,115,94,4,rust,2);
        }
        for(int i=0;i<10;i++){
            int digit=(i+1)%10;
            char s[]={char('0'+digit),0};
            button(A(int(A::Digit)+digit),13+(i%5)*92,131+59*(i/5),85,52,s,mint,navy,Font::title);
        }
        button(A::ExactStart,13,251,454,57,"Start timer",pine,milk);
    }
    void timer(){
        if(w.timerEditor){exactTimer();return;}
        const bool done=w.page==P::Finished;
        box(0,0,width,height,done?rgb(0xffe1aa):paper);head("Timer");
        const int seconds=w.active()?int((w.remaining()+999)/1000):w.preset;
        char buf[12]{};formatTimer(buf,seconds);
        if(!done)button(A::Nook,379,8,93,45,"Cabin",dark,milk,Font::label);
        if(done){
            cub(w.hw.talking()?Story::Speak:Story::Win,int(w.now%2670),93,135,.68f);
            if(w.session!=Session::Ordinary&&!w.returnGame){
                const bool study=w.session==Session::Study;
                text(308,131,study?"Good work!":"Break's over",Font::heading,navy,true,292);
                text(308,166,study?"Time for cocoa?":"One more chapter?",Font::body,rust);
                pair(A::Done,"Done",study?A::Tea:A::Study,study?"5 min break":"25 min focus",orange);
                return;
            }
            text(304,155,"Time's up!",Font::big,navy);
            pair(A::Done,w.returnGame?"Back to game":"Done",A::Repeat,"Repeat",orange);return;
        }
        const bool says=w.hw.talking();
        const bool asking=!w.active()&&(w.promptAt>=0||w.hw.mic==Mic::Listening);
        if(asking){
            cub(says?Story::Speak:Story::Listen,0,82,105,.54f);
            text(302,103,"How long?",Font::heading,navy,true,300);
            text(302,139,"Try seven minutes",Font::body,pine,true,300);
            box(34,174,412,6,orange,3);
            text(240,218,"Say the number and the unit",Font::body,pine);
            button(A::EditTimer,13,251,454,57,"Enter by hand",mint,navy);
            return;
        }else{
            if(says)cub(Story::Speak,0,81,97,.54f);
            text(says?303:240,80,w.paused?"Paused":w.deadline?"Counting down":"Tap the time to edit",Font::body,rust);
            const bool small=says&&size(buf,Font::digits)>320;
            text(says?303:240,small?142:157,buf,small?Font::big:Font::digits,navy,true,says?320:470);
        }
        box(34,174,412,9,orange,4);box(34,174,w.active()?int(w.remaining()*412/(1000*w.duration)):412,9,rust,4);
        if(w.active()){
            char label[44];const int d=w.duration;
            if(d>=3600){
                int n=std::snprintf(label,sizeof label,"Set for %d hr",d/3600);
                if(d/60%60)n+=std::snprintf(label+n,sizeof label-n," %d min",d/60%60);
                if(d%60)std::snprintf(label+n,sizeof label-n," %d sec",d%60);
            }
            else if(d%60&&d>=60)std::snprintf(label,sizeof label,"Set for %d min %d sec",d/60,d%60);
            else if(d>=60)std::snprintf(label,sizeof label,"Set for %d min",d/60);
            else std::snprintf(label,sizeof label,"Set for %d sec",d);
            text(240,222,label,Font::body,pine);
            pair(A::Cancel,"Cancel",A::Pause,w.paused?"Resume":"Pause",orange);
        }else{
            hit(A::EditTimer,44,59,392,118);
            button(A::Minus,13,193,106,48,"-1 min",orange);
            button(A::Plus,128,193,106,48,"+1 min",orange);
            button(A::Five,243,193,106,48,"+5 min",orange);
            button(A::Try,358,193,109,48,"Try 5s",orange);
            if(w.voice){
                button(A::Listen,13,251,187,57,"Say a time",gold);
                button(A::Start,210,251,257,57,"Start timer",pine,milk);
            }else button(A::Start,13,251,454,57,"Start timer",pine,milk);
        }
    }
    void weather(){
        auto &wx=w.hw.weather;head("Weather");
        button(A::Units,400,8,71,45,w.celsius?"C / F":"F / C",milk,navy,Font::label);
        if(!w.weatherFresh()){
            if(w.hw.talking())cub(Story::Speak,0,75,110,.57f);
            else image(Image::small,17,72);
            text(303,97,!w.hw.online?"Wi-Fi needed":wx.havePlace?"Updating weather":"Choose a city",Font::title,navy);
            text(302,135,netText(w.hw.net),Font::body,pine,true,330);
            text(302,167,"City lookup uses Open-Meteo.",Font::label,pine);
            text(240,228,"No audio is sent.",Font::label,navy);
            if(w.hw.online)pair(A::Network,"Wi-Fi",wx.havePlace?A::Refresh:A::City,wx.havePlace?"Refresh":"Find city");
            else button(A::Network,13,251,454,57,"Wi-Fi settings",pine,milk);
            return;
        }
        char temp[48]{};auto deg=[&](int t){return displayTemp(t,w.celsius);};
        const bool says=w.hw.talking();
        if(says)cub(Story::Speak,0,63,82,.42f);
        text(says?297:240,72,wx.place,Font::label,pine,true,says?353:440);
        std::snprintf(temp,sizeof temp,"%d %c   %s",deg(wx.temp),w.celsius?'C':'F',condition(wx.code));
        text(says?297:240,120,temp,Font::big,navy,true,says?350:470);
        std::snprintf(temp,sizeof temp,"High %d   Low %d   /   Updated %d min ago",deg(wx.hi),deg(wx.lo),int((w.hw.epoch-wx.sampled)/60));
        text(240,148,temp,Font::label,pine);
        for(int i=0;i<4;i++){
            int x=120*i+60,h=wx.hours[i];
            std::snprintf(temp,sizeof temp,"%d %s",h%12?h%12:12,h<12?"AM":"PM");
            text(x,176,temp,Font::label,navy);
            std::snprintf(temp,sizeof temp,"%d %c",deg(wx.upcoming[i]),w.celsius?'C':'F');
            text(x,202,temp,Font::title,navy);text(x,223,condition(wx.codes[i]),Font::hint,pine);
        }
        text(240,242,"Forecast by Open-Meteo",Font::hint,pine);
        pair(A::Network,"Location",A::Refresh,"Refresh");
    }
    void nightPage(){
        box(0,0,width,height,rgb(0x0b1a30));head("Night shift",gold);
        button(A::Breathe,366,8,105,45,"Breathe",dark,milk,Font::label);
        // Keep this dim and quiet. Slow breathing follows the same clock as
        // the dream bubble. No tap here can enable voice.
        for(int i=0;i<33;i++){
            const int x=13+i*89%459, y=61+(i*127)%157;
            if((x>211&&y<191)||(x<174&&y>114))continue;
            dot(x,y,gold,132);
            if(!(i%6))layer(Image::spark,{float(x),float(y),0,.29f,.29f},178);
        }
        box(126,64,32,32,gold,16);box(136,58,30,30,rgb(0x0b1a30),15);
        if(w.rainEnd)for(int i=0;i<14;i++){
            const int y=55+(i*137+int(w.now/26%118))%118,x=22+i*123%176;
            for(int k=0;k<6;k++)dot(x-(k>>1),y+k,rgb(0x75c8dc),105);
        }
        if(w.hw.talking())cub(Story::Speak,0,103,128,.73f);
        else cub(Story::Bed,0,103,120,.81f);
        layer(Image::quilt,{105,226});
        clock(350,144,gold,w.minutes());date(351,180,gold);
        char txt[42]{};int n=int(max(0,int((w.rainEnd-w.now)/1000)));
        if(w.rainEnd)std::snprintf(txt,sizeof txt,"Rain   %02d:%02d",n/60,n%60);
        else std::snprintf(txt,sizeof txt,"15 minutes of rain");
        text(348,217,txt,Font::label,orange);
        button(A::Rain,13,251,219,57,w.rainEnd?"Stop rain":"Play rain",dark,gold);
        button(A::Close,242,251,225,57,"Lights on",pine,milk);
    }
    void gift(){
        box(0,0,width,height,paper);
        const auto n=w.hw.note;
        if(w.page==P::Unwrap){
            head("A gift for you",navy,false);image(Image::small,26,82);
            text(306,109,"Merry Christmas!",Font::heading,rust,true,310);
            text(306,158,"Telly has a message",Font::body,navy);
            text(306,185,"from home.",Font::body,navy);
            button(A::Play,13,247,454,61,"Open my present",rust,milk);return;
        }
        if(w.page==P::Erase){
            head("Erase recording?");
            text(240,119,"Your saved message and any",Font::title,navy);
            text(240,155,"previous copy will be deleted.",Font::title,navy);
            text(240,197,"This cannot be undone.",Font::body,rust);
            pair(A::Back,"Keep it",A::Erase,"Delete",orange,rust);return;
        }
        if(w.page==P::Record){
            const bool rec=n==Note::Recording||n==Note::Opening;
            head(rec?"Recording":"A new message",navy,!rec);
            if(rec){
                char txt[28];std::snprintf(txt,sizeof txt,"%02d / 20 sec",w.hw.recorded/16000);
                text(240,125,txt,Font::big,rust);
                box(39,155,402,14,orange,7);box(39,155,clamp(w.hw.peak*402/14000,0,402),14,leaf,7);
                text(240,212,"Microphone on. Speak near the front.",Font::body,pine);
                button(A::StopRecording,13,251,454,57,"Stop",rust,milk);
            }else{
                text(240,99,"Up to 20 seconds",Font::heading,navy);
                text(240,142,"Tap Record to turn on the microphone.",Font::body,pine);
                text(240,173,"Listen back before saving on this TV.",Font::body,pine);
                text(240,211,"Saved audio is unencrypted. Keep it personal.",Font::label,rust);
                if(w.hw.codec&&w.hw.store)pair(A::Back,"Cancel",A::ConfirmRecord,"Record",orange,rust);
                else text(240,280,"Audio or storage unavailable",Font::title,rust);
            }
            return;
        }
        if(w.page==P::Review){
            head(n==Note::Saving?"Saving...":"Listen back",navy,n!=Note::Saving);
            const int sec=(w.hw.recorded+15999)/16000;char txt[38];std::snprintf(txt,sizeof txt,"Your %d second message",sec);
            text(240,98,txt,Font::title,pine);
            if(n==Note::Saving){text(240,181,"Leave power connected.",Font::body,rust);return;}
            button(w.hw.playing?A::Stop:A::Play,58,125,364,55,w.hw.playing?"Stop playback":"Play recording",orange);
            text(240,219,w.hw.hasNote?"Save replaces your previous message.":"Only Save keeps this after power off.",Font::body,rust);
            pair(A::Discard,"Discard",A::Keep,"Save",orange);return;
        }
        head("A note from home");
        if(n==Note::Erasing){text(240,153,"Erasing...",Font::heading,rust);return;}
        if(w.hw.talking())cub(Story::Speak,0,75,123,.62f);
        else image(Image::small,11,75);
        text(303,96,w.hw.hasNote?"Your message":"Christmas special",Font::title,navy);
        text(303,130,w.hw.hasNote?"Wrap it for the next startup.":"Record a surprise for someone.",Font::label,pine);
        button(w.hw.playing?A::Stop:A::Play,151,153,304,56,w.hw.playing?"Stop":w.hw.hasNote?"Play message":"Hear sample",rust,milk);
        if(w.hw.hasNote){
            button(A::Record,10,249,156,58,"Re-record",orange);
            button(A::Delete,173,249,115,58,"Erase",orange,rust);
            button(A::Wrap,295,249,175,58,"Wrap gift",pine,milk);
        }else button(A::Record,13,251,454,57,"Record a message",pine,milk);
    }
    void settings(){
        if(w.hw.talking()){
            // Keep volume and a way to end the spoken sample under a finger.
            button(A::Stop,9,8,68,45,"Back",milk,navy,Font::label);
            text(240,38,"Sound check",Font::title,navy);
            cub(Story::Speak,0,125,155,1.02f);
            char level[24];std::snprintf(level,sizeof level,"Volume   %d",w.volume);
            text(354,107,level,Font::title,navy);
            button(A::SoundDown,255,130,94,57,"-",mint,navy,Font::heading);
            button(A::SoundUp,360,130,94,57,"+",mint,navy,Font::heading);
            button(A::Stop,255,209,199,58,"Stop",pine,milk);
            return;
        }
        head("Settings");
        button(A::Radio,372,8,99,45,"Radio",gold,navy,Font::label);
        char txt[48];
        for(int i=0;i<2;i++){
            const int y=70+58*i;
            std::snprintf(txt,sizeof txt,"%s   %d",i?"Light":"Volume",i?w.brightness:w.volume);
            text(19,y+32,txt,Font::body,navy,false);
            button(i?A::Dim:A::SoundDown,160,y,66,48,"-");
            button(i?A::Bright:A::SoundUp,233,y,66,48,"+");
            button(i?A::Flip:A::VoiceTest,310,y,157,48,i?"Flip screen":"Test sound",gold);
        }
        button(A::Voice,13,190,143,53,w.voice?"Voice on":"Voice off",leaf,milk);
        button(A::Clock,163,190,136,53,"Set time",leaf,milk);
        button(A::GiftMode,306,190,161,53,w.giftQueued?"Gift on":"Gift Mode",w.giftQueued?gold:rust,w.giftQueued?navy:milk);
        button(A::Network,13,251,239,57,"Wi-Fi and location",pine,milk);
        button(A::Gift,262,251,205,57,"Message",gold,navy);
    }
    void setTime(){
        head("Set time");
        clock(240,119,navy,w.editMinute);
        button(A::Hour,13,137,105,47,"Hour");
        button(A::Ten,127,137,105,47,"+10 min");
        button(A::Minute,241,137,105,47,"+1 min");
        button(A::Half,355,137,112,47,"AM / PM");
        if(w.hw.epoch){
            char t[33]{};const int offset=w.autoZone?w.automaticOffset()/60:w.zone;
            int a=offset<0?-offset:offset;
            std::snprintf(t,sizeof t,"%s UTC%c%02d:%02d",w.autoZone?"Auto":"Set",offset>=0?'+':'-',a/60,a%60);
            button(A::ZoneMinus,13,192,98,45,"-15 min",orange,navy,Font::label);
            button(A::ResetZone,120,192,240,45,t,milk,navy,Font::label);
            button(A::ZonePlus,369,192,98,45,"+15 min",orange,navy,Font::label);
            pair(A::Manual,"Network time",A::Apply,"Use shown time");
        }else{
            text(240,221,"Manual time resets when power is lost.",Font::label,pine);
            pair(A::Network,"Wi-Fi",A::Apply,"Set time");
        }
    }
    #include "teaching.inc"
    void voice(){
        if(w.page==P::Help){
            head("Try a phrase");
            box(18,65,444,116,milk,17);
            text(240,93,"Timers from 1 second to 24 hours",Font::body,pine);
            text(240,121,"Set a timer for seven minutes",Font::body,navy);
            text(240,148,"One minute and thirty seconds",Font::body,navy);
            text(240,171,"An hour and a half",Font::label,rust);
            text(240,209,"Time left     Pause     Resume     Stop timer",Font::label,navy);
            text(240,240,"What time is it?     What's the weather?",Font::body,navy);
            text(240,271,"Study with me     Breathe     Stop",Font::body,navy);
            text(240,301,"Play rain    Stop rain    Stop radio",Font::body,navy);
            return;
        }
        setupVoice();
    }
    void keyboard(){
        const bool secret=w.field==Input::Password;
        button(A::Back,5,5,64,42,"Back",milk,navy,Font::label);
        text(242,32,secret?"Wi-Fi password":w.field==Input::SSID?"Wi-Fi name":"City or ZIP",Font::body,navy);
        button(A::Clear,407,5,68,42,"Clear",milk,navy,Font::label);
        box(7,51,466,37,navy,8);
        char visible[64]{};
        for(int i=0;i<w.entrySize;i++)visible[i]=secret?'*':w.entry[i];
        const char *start=visible;
        while(*start && size(start,Font::body)>407)start++;
        text(18,76,start,Font::body,milk,false,411);
        char cnt[8];std::snprintf(cnt,sizeof cnt,"%d",clamp(w.entrySize,0,63));
        text(453,76,cnt,Font::label,gold);
        for(int j=0;j<4;j++){
            const char *r=keyRow(w.symbols,w.shift,j);
            for(int i=0;i<10;i++){
                char key[2]={r[i],0};
                button(A(int(A::Key)+int(r[i])),3+i*48,93+45*j,43,41,key,milk,navy,Font::body);
            }
        }
        button(A::Shift,3,273,76,44,w.shift?"abc":"Shift",w.shift?gold:mint,navy,Font::label);
        button(A::Symbols,83,273,73,44,w.symbols?"abc":"#$%",w.symbols?gold:mint,navy,Font::label);
        button(A::Space,160,273,110,44,"Space",mint,navy,Font::label);
        button(A::Bksp,274,273,86,44,"Delete",mint,navy,Font::label);
        button(A::Next,364,273,113,44,w.field==Input::City?"Search":"Done",pine,milk);
    }
    void network(){
        if(w.page==P::Campus){
            head("Stanford Wi-Fi");
            // The QR contains the public RNT address only, with a 4-module quiet zone.
            box(12,63,132,132,0xffff);
            for(unsigned j=0;j<25;j++)for(unsigned i=0;i<25;i++)
                if((registrationCode[j]>>i)&1)box(28+int(4*i),79+int(4*j),4,4,0);
            text(311,80,"Register this TV first at",Font::label,navy,true,306);
            text(311,109,"rnt.stanford.edu",Font::title,pine,true,308);
            text(311,142,"TV Wi-Fi address",Font::label,navy);
            text(311,173,w.hw.station[0]?w.hw.station:"See address on TV",Font::title,navy,true,311);
            text(240,216,"Open network. Palo Alto, CA by default.",Font::label,pine,true,458);
            text(240,238,w.hw.savedWifi?"Joining replaces your saved Wi-Fi.":"Sign in on your phone or computer.",Font::hint,rust);
            button(A::CampusRemember,12,252,199,56,w.rememberCampus?"[x] Remember":"[ ] Remember",w.rememberCampus?gold:milk,navy,Font::label);
            button(A::CampusConnect,222,252,246,56,"Join Stanford",pine,milk);
        }else if(w.page==P::ConfirmNetwork){
            head("Connect Wi-Fi?");
            text(240,92,w.ssid,Font::title,navy,true,440);
            text(240,130,"Uses network time and Open-Meteo.",Font::body,pine);
            text(240,160,"The microphone stays local.",Font::body,pine);
            button(A::SaveWifi,16,176,448,43,w.remember?"[x] Remember Wi-Fi":"[ ] Remember Wi-Fi",w.remember?orange:mint);
            text(240,239,w.remember?"Saved credentials are unencrypted on the board.":"Session only. No saved Wi-Fi after power off.",Font::hint,rust);
            pair(A::Back,"Cancel",A::Connect,"Connect");
        }else if(w.page==P::Forget){
            head("Forget Wi-Fi?");
            text(240,122,"Disconnect and remove the saved",Font::body,navy);
            text(240,152,"network, password and weather city.",Font::body,navy);
            text(240,196,"Your gift recording stays.",Font::body,pine);
            pair(A::Back,"Cancel",A::ConfirmForget,"Forget Wi-Fi",mint,rust);
        }else if(w.page==P::CityChoice){
            head("Your forecast area",navy,false);
            text(240,108,w.hw.weather.candidate,Font::title,navy,true,448);
            text(240,155,"Use this place for weather and time?",Font::body,pine);
            text(240,196,"Location data by GeoNames",Font::label,navy);
            pair(A::Another,"Search again",A::SelectCity,"Use this place");
        }else{
            const bool campus=!std::strcmp(w.ssid,"Stanford");
            head("Wi-Fi  2.4 GHz");
            button(A::Campus,353,8,119,45,"Stanford",gold,navy,Font::label);
            const char *status=netText(w.hw.net);
            if(campus && w.hw.net==Link::NoWifi)status="Check registration or signal";
            if(campus && w.hw.net==Link::NoTime)status="Waiting for time. Check registration.";
            text(240,82,status,Font::body,w.hw.online?pine:rust,true,458);
            button(A::EnterSSID,12,96,279,51,w.ssid[0]?w.ssid:"Network name",milk,navy,Font::body);
            button(A::EnterPass,301,96,167,51,campus?"Registration":w.password[0]?"Password set":w.knownNetwork?"Change key":"Password",milk,navy,Font::label);
            button(A::Connect,12,158,279,50,w.hw.online?"Reconnect":"Connect",pine,milk);
            button(A::Forget,301,158,167,50,"Forget",orange,rust);
            text(240,236,w.hw.weather.havePlace?w.hw.weather.place:"Palo Alto, CA   /   Pacific time",Font::label,pine);
            button(w.hw.online?A::City:A::Back,12,251,456,57,w.hw.online?"Find city or ZIP":(w.hw.savedWifi||w.hw.net==Link::Joining)?"Back to settings":"Use offline",w.hw.online?leaf:mint,w.hw.online?milk:navy);
        }
    }
    #include "games_paint.inc"
    #include "radio_paint.inc"
    #include "welcome.inc"
    // A compact talking portrait for pages without a full-size Willow.
    // Keep the side buttons and all body controls available during speech.
    void reply(){
        switch(w.page){
        case P::Home:case P::Timer:case P::Finished:case P::Weather:case P::Night:
        case P::Settings:case P::Gift:case P::Nook:case P::Breathe:case P::Radio:case P::Welcome:return;
        default:break;
        }
        if(w.page==P::PlayGame && w.game.stage==Stage::Play){
            box(89,4,55,46,night,13);
            cub(Story::Speak,0,117,27,.27f,false,true);return;
        }
        const bool keyboard=w.page==P::Keyboard;
        const int mid=keyboard?25:29;
        box(90,2,300,keyboard?46:54,navy,15);
        cub(Story::Speak,0,142,mid+1,keyboard?.31f:.36f,false,true);
        text(279,mid+7,w.bannerEnd>w.now?w.banner:"Telly",Font::body,milk,true,205);
    }
    void frame(){
        w.targets=0;
        if(w.page!=P::Home)box(0,0,480,320,blue);
        switch(w.page){
        case P::Home:home();break;
        case P::Nook:nook();break;
        case P::Breathe:breathing();break;
        case P::Games:gamesMenu();break;
        case P::Radio:airScreen();break;
        case P::Welcome:welcome();break;
        case P::PlayGame:gameScreen();break;
        case P::Timer:case P::Finished:timer();break;
        case P::Weather:weather();break;
        case P::Night:nightPage();break;
        case P::Gift:case P::Unwrap:case P::Record:case P::Review:case P::Erase:gift();break;
        case P::Settings:settings();break;
        case P::Voice:case P::Help:voice();break;
        case P::Teach:training();break;
        case P::SetTime:setTime();break;
        case P::Keyboard:keyboard();break;
        case P::Network:case P::ConfirmNetwork:case P::Forget:case P::CityChoice:case P::Campus:network();break;
        }
        if(w.hw.talking())reply();
        if(w.bannerEnd>w.now || w.hw.mic==Mic::Listening){
            if(w.hw.talking() && w.page!=P::Home && w.page!=P::Night && w.page!=P::Weather &&
               w.page!=P::Settings && w.page!=P::Timer && w.page!=P::Finished && w.page!=P::Gift)return;
            const char *msg=w.hw.mic==Mic::Listening?"Listening...":w.banner;
            if(w.page==P::Home){
                // Borrow the date line for brief feedback, leaving both the
                // clock and Telly's raised paw unobstructed.
                const bool hearing=w.hw.mic==Mic::Listening;
                const int wide=max(142,min(224,size(msg,Font::body)+(hearing?70:24)));
                box(360-wide/2,5,wide,41,pine,16);
                if(hearing)levels(373-wide/2,25,w.hw.signal,gold);
                text(360+(hearing?16:0),32,msg,Font::body,milk,true,wide-(hearing?52:16));
                return;
            }
            const bool shorter=w.page==P::Timer||w.page==P::Settings||w.page==P::Games||w.page==P::Radio;
            box(83,7,shorter?290:314,46,pine,13);
            const bool listening=w.hw.mic==Mic::Listening;
            text((shorter?228:240)+(listening?12:0),36,msg,Font::body,milk,true,shorter?277:296);
            if(listening)levels(shorter?119:131,29,w.hw.signal,gold);
        }
    }
};
}
void paint(World &w,const uint8_t *art,Color *pixels){Canvas{w,art,pixels}.frame();w.dirty=false;}
}

