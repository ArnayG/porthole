#include "world.hpp"
#include "atlas.hpp"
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
        if(x==0&&y==0&&!d.mask&&d.width==width&&d.height==height){
            std::memcpy(out,src,framePixels*2);return;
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
        if(w.autoZone&&!w.hw.weather.havePlace)std::strcat(buf," UTC");
        text(x,y,buf,Font::body,c);
    }
    void clock(int x,int y,Color c,int t){
        if(t<0){button(A::Clock,x-106,y-55,212,56,"Set time",pine,milk,Font::title);return;}
        char time[14]{};std::snprintf(time,sizeof time,"%d:%02d",t/60%12?t/60%12:12,t%60);
        int total=size(time,Font::digits);
        text(x-18,y,time,Font::digits,c);
        text(x+total/2+4,y,t<720?"AM":"PM",Font::label,c);
    }
    void home(){
        image(Image::day,0,0);
        // Snow drifts behind the host. Keep the clock and touch areas clear.
        for(int n=0;n<36;n++){
            const int y=int((n*103+w.now/(31+n%5*8))%221);
            const int drift=int((w.now/132+n*13)%54);
            const int x=(n*83+(drift>27?54-drift:drift))%485;
            if(x>210&&x<461&&y<60)continue;
            dot(x,y,0xffff,225);dot(x+1,y,0xffff,200);dot(x,y+1,0xffff,200);
            if(n%3==1){dot(x+1,y+1,0xffff,255);dot(x+2,y,0xffff,150);dot(x,y-1,0xffff,150);}
        }
        box(0,219,480,22,rgb(0xc57648));box(0,218,480,6,rgb(0xfbad63));
        const int t=int(w.now%6100);
        Image pose=Image::host;
        if(w.hw.mic==Mic::Listening)pose=Image::listen;
        else if(w.hw.playing)pose=(w.now/150%3==0)?Image::host:Image::call;
        else if(t>=1970 && t<2140)pose=Image::blink;
        else if((t>=1750 && t<2440)||(t>=4690 && t<5180))pose=Image::nod;
        box(14,221,182,10,rgb(0x8b4436),5);image(pose,9,19);
        hit(A::Cardinal,4,60,202,176);
        box(7,7,49,45,pine,13);image(Image::gear,18,16);hit(A::Settings,0,0,61,58);
        date(345,36,navy);clock(345,111,navy,w.minutes());
        if(w.minutes()>=0)hit(A::Clock,209,4,271,124);
        char textbuf[52]{};
        if(w.active()){
            int s=int((w.remaining()+999)/1000);
            std::snprintf(textbuf,sizeof textbuf,"%s %02d:%02d",w.paused?"Paused":"Timer",s/60,s%60);
        }else if(w.weatherFresh()){
            auto &wx=w.hw.weather;std::snprintf(textbuf,sizeof textbuf,"%d %c   %s",displayTemp(wx.temp,w.celsius),w.celsius?'C':'F',condition(wx.code));
        }else std::snprintf(textbuf,sizeof textbuf,"%s",w.hw.weather.havePlace?"Weather":"Set up weather");
        button(w.active()?A::Timer:A::Weather,224,128,231,48,textbuf,w.active()?gold:paper,navy,Font::body);
        const bool mic=w.voice && w.hw.mic!=Mic::Failed;
        box(243,186,195,45,pine,18);
        image(Image::mic,255,196);
        if(!mic)for(int n=0;n<21;n++)box(255+n,197+n,3,3,gold);
        text(352,215,mic?(w.hw.mic==Mic::Starting?"Starting...":"Hey, Willow"):"Voice off",Font::label,milk);
        hit(A::Voice,243,186,195,45);
        static constexpr A nav[]={A::Weather,A::Timer,A::Games,A::Night};
        static constexpr const char *names[]={"Weather","Timer","Games","Night"};
        box(0,240,480,80,pine);
        for(int i=0;i<4;i++){
            if(i)box(i*120,253,1,52,leaf);
            image(Image(int(Image::weather)+i),i*120+45,250);
            text(i*120+60,305,names[i],Font::body,milk);
            hit(nav[i],120*i,240,120,80);
        }
    }
    void timer(){
        const bool done=w.page==P::Finished;
        box(0,0,width,height,done?rgb(0xffe1aa):paper);head("Timer");
        const int seconds=w.active()?int((w.remaining()+999)/1000):w.preset;
        char buf[20]{};std::snprintf(buf,sizeof buf,"%02d:%02d",seconds/60,seconds%60);
        if(done){
            image(Image::small,22,81);text(304,155,"Time's up!",Font::big,navy);
            pair(A::Done,w.returnGame?"Back to game":"Done",A::Repeat,"Repeat",orange);return;
        }
        text(240,80,w.paused?"Paused":w.deadline?"Counting down":"Set a timer",Font::body,rust);
        text(240,157,buf,Font::digits,navy);
        box(34,174,412,9,orange,4);box(34,174,w.active()?int(w.remaining()*412/(1000*w.duration)):412,9,rust,4);
        if(w.active()){
            pair(A::Cancel,"Cancel",A::Pause,w.paused?"Resume":"Pause",orange);
        }else{
            button(A::Minus,13,193,106,48,"-1 min",orange);
            button(A::Plus,128,193,106,48,"+1 min",orange);
            button(A::Five,243,193,106,48,"+5 min",orange);
            button(A::Try,358,193,109,48,"Try 5s",orange);
            button(A::Start,13,251,454,57,"Start timer",pine,milk);
        }
    }
    void weather(){
        auto &wx=w.hw.weather;head("Weather");
        button(A::Units,400,8,71,45,w.celsius?"C / F":"F / C",milk,navy,Font::label);
        if(!w.weatherFresh()){
            image(Image::small,17,72);
            text(303,97,!w.hw.online?"Wi-Fi needed":wx.havePlace?"Updating weather":"Choose a city",Font::title,navy);
            text(302,135,netText(w.hw.net),Font::body,pine,true,330);
            text(302,167,"City lookup uses Open-Meteo.",Font::label,pine);
            text(240,228,"No audio is sent.",Font::label,navy);
            if(w.hw.online)pair(A::Network,"Wi-Fi",wx.havePlace?A::Refresh:A::City,wx.havePlace?"Refresh":"Find city");
            else button(A::Network,13,251,454,57,"Wi-Fi settings",pine,milk);
            return;
        }
        char temp[48]{};auto deg=[&](int t){return displayTemp(t,w.celsius);};
        text(240,72,wx.place,Font::label,pine,true,440);
        std::snprintf(temp,sizeof temp,"%d %c   %s",deg(wx.temp),w.celsius?'C':'F',condition(wx.code));
        text(240,120,temp,Font::big,navy);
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
        box(0,0,width,height,night);head("Night shift",gold);
        box(380,56,53,53,gold,26);box(398,40,53,53,night,26);
        for(auto p:{Point{50,90},Point{21,190},Point{122,74},Point{440,138},Point{387,190},Point{330,64}})
            box(p.x,p.y,3,3,gold);
        clock(240,145,gold,w.minutes());date(240,183,gold);
        char txt[42]{};int n=int(max(0,int((w.rainEnd-w.now)/1000)));
        if(w.rainEnd)std::snprintf(txt,sizeof txt,"Rain   %02d:%02d",n/60,n%60);
        else std::snprintf(txt,sizeof txt,"Soft rain for 15 minutes");
        text(240,221,txt,Font::label,orange);
        button(A::Rain,13,251,219,57,w.rainEnd?"Stop rain":"Play rain",dark,gold);
        button(A::Close,242,251,225,57,"Lights on",pine,milk);
    }

    void gift(){
        box(0,0,width,height,paper);
        const auto n=w.hw.note;
        if(w.page==P::Unwrap){
            head("A gift for you",navy,false);image(Image::small,26,82);
            text(306,109,"Merry Christmas!",Font::heading,rust,true,310);
            text(306,158,"Willow has a message",Font::body,navy);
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
        image(Image::small,11,75);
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
        head("Settings");
        char txt[48];
        for(int i=0;i<2;i++){
            const int y=70+58*i;
            std::snprintf(txt,sizeof txt,"%s   %d",i?"Light":"Volume",i?w.brightness:w.volume);
            text(19,y+32,txt,Font::body,navy,false);
            button(i?A::Dim:A::SoundDown,160,y,66,48,"-");
            button(i?A::Bright:A::SoundUp,233,y,66,48,"+");
            button(i?A::Flip:A::VoiceTest,310,y,157,48,i?"Flip screen":"Test sound",gold);
        }
        button(A::Voice,13,190,219,53,w.voice?"Voice on":"Voice off",leaf,milk);
        button(A::Clock,242,190,225,53,"Set time",leaf,milk);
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
            char t[33]{};const int offset=w.autoZone?(w.hw.weather.havePlace?w.hw.weather.offsetSeconds/60:0):w.zone;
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
    void voice(){
        if(w.page==P::Help){
            head("Try a phrase");
            const char *lines[]={"What time is it?","What's the weather?","Set a three minute timer","How much time is left?","Play my message","Play rain sounds","Turn off the microphone"};
            for(int i=0;i<7;i++)text(240,86+i*34,lines[i],Font::body,navy);
            return;
        }
        head("Hey, Willow");
        const auto m=w.hw.mic;
        const char *s=m==Mic::Failed?"Voice unavailable":!w.voice?"Microphone off":m==Mic::Starting?"Starting...":m==Mic::Listening?"Listening...":"Wake phrase on";
        text(240,94,s,Font::title,navy);
        text(240,133,w.voice?"Say Hey, Willow. Pause, then ask.":"Enable the mic until power off.",Font::body,pine);
        text(240,161,"Commands stay on this TV.",Font::body,pine);
        if(w.voice)button(A::Listen,106,182,268,50,"Listen once",gold);
        else text(240,205,"Record also turns the mic on briefly.",Font::label,pine);
        pair(A::Help,"Phrases",w.voice?A::Disable:A::Enable,w.voice?"Turn mic off":"Enable voice");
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
            text(240,216,"Open network. Stanford, CA time and weather.",Font::label,pine,true,458);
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
            text(240,236,"City searches go to Open-Meteo.",Font::label,pine);
            button(w.hw.online?A::City:A::Back,12,251,456,57,w.hw.online?"Find city or ZIP":(w.hw.savedWifi||w.hw.net==Link::Joining)?"Back to settings":"Use offline",w.hw.online?leaf:mint,w.hw.online?milk:navy);
        }
    }
    #include "games_paint.inc"
    void frame(){
        w.targets=0;
        if(w.page!=P::Home)box(0,0,480,320,blue);
        switch(w.page){
        case P::Home:home();break;
        case P::Games:gamesMenu();break;
        case P::PlayGame:gameScreen();break;
        case P::Timer:case P::Finished:timer();break;
        case P::Weather:weather();break;
        case P::Night:nightPage();break;
        case P::Gift:case P::Unwrap:case P::Record:case P::Review:case P::Erase:gift();break;
        case P::Settings:settings();break;
        case P::Voice:case P::Help:voice();break;
        case P::SetTime:setTime();break;
        case P::Keyboard:keyboard();break;
        case P::Network:case P::ConfirmNetwork:case P::Forget:case P::CityChoice:case P::Campus:network();break;
        }
        if(w.bannerEnd>w.now || w.hw.mic==Mic::Listening){
            const char *msg=w.hw.mic==Mic::Listening?"Listening...":w.banner;
            box(83,7,314,46,pine,13);
            text(240,36,msg,Font::body,milk,true,296);
        }
    }
};
}
void paint(World &w,const uint8_t *art,Color *pixels){Canvas{w,art,pixels}.frame();w.dirty=false;}
}

