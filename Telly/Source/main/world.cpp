#include "world.hpp"
#include <cstdio>
#include <cstring>

namespace port {
using P=Page; using A=Action; using C=Command; using R=Request;
int displayTemp(int c,bool celsius){
    if(celsius)return c;
    return (c*9+(c<0?-2:2))/5+32;
}
const char *condition(int code){
    if(code<=1)return "Clear";
    if(code<=3)return "Cloudy";
    if(code<=48)return "Fog";
    if((code>=71&&code<=77)||code==85||code==86)return "Snow";
    if(code>=95)return "Thunder";
    return "Rain";
}
const char *netText(Link s){
    switch(s){
    case Link::Off:return "Wi-Fi is off";
    case Link::Joining:return "Connecting to Wi-Fi";
    case Link::Clock:return "Setting clock";
    case Link::Place:return "Check the place";
    case Link::Geocoding:return "Finding your city";
    case Link::Fetching:return "Getting forecast";
    case Link::Online:return "Connected";
    case Link::NoWifi:return "Check Wi-Fi and password";
    case Link::NoTime:return "Waiting for network time";
    case Link::NoCity:return "Try another town or ZIP";
    case Link::Error:return "Forecast unavailable";
    }
    return "Offline";
}
const char* keyRow(bool special,bool caps,int row){
    static const char *normal[]={"1234567890","qwertyuiop","asdfghjkl-","zxcvbnm_@."};
    static const char *upper[]={"1234567890","QWERTYUIOP","ASDFGHJKL-","ZXCVBNM_@."};
    static const char *sym[]={"!@#$%^&*()","~`_-+=[]{}","|\\:;\"'<>,.","?/*+!#$%&@"};
    return special?sym[row]:caps?upper[row]:normal[row];
}
void Phrase::number(int v){
    if(v<0){add(words::minus);v=-v;}
    if(v>=200){add(words::more);return;}
    if(v>=100){add(words::hundred);v-=100;if(!v)return;}
    add(words::Word(v));
}
int64_t World::localEpoch()const{
    if(!hw.epoch)return 0;
    int off=autoZone?(hw.weather.havePlace?hw.weather.offsetSeconds:0):zone*60;
    return hw.epoch+off;
}
int World::minutes()const{
    if(manualAt>=0)return (manualMinute+int((now-manualAt)/60000))%1440;
    if(auto t=localEpoch())return (t/60)%1440;
    return -1;
}
bool World::weatherFresh()const{
    return hw.weather.ready && hw.epoch>=hw.weather.sampled &&
           hw.epoch-hw.weather.sampled<7200;
}
bool World::blocked()const{
    return page==P::Keyboard || page==P::Record || page==P::Review || page==P::Erase ||
           page==P::ConfirmNetwork || page==P::Forget || page==P::Unwrap ||
           hw.note==Note::Saving || hw.note==Note::Erasing;
}
void World::change(P p){
    if(page==P::Night && p!=page)rainEnd=0;
    if((page==P::Network || page==P::Keyboard || page==P::ConfirmNetwork) && p!=P::ConfirmNetwork && p!=P::Keyboard && p!=P::Network && p!=P::Forget)
        std::memset(password,0,sizeof password);
    if(page==P::Keyboard && p!=page){std::memset(entry,0,sizeof(entry));entrySize=0;}
    page=p;dirty=true;targets=0;bannerEnd=0;cancelTouch();
}
void World::message(const char *str){
    std::snprintf(banner,sizeof banner,"%s",str);bannerEnd=now+2600;dirty=true;
}
Action World::hit(int x,int y)const{
    for(int n=targets-1;n>=0;n--){
        const auto &b=buttons[n];
        if(x>=b.x&&y>=b.y&&x<b.x+b.w&&y<b.y+b.h)return b.action;
    }
    return A::None;
}
void World::touch(bool pressed,int x,int y){
    if(pressed&&!down){
        sx=x;sy=y;started=page;armed=hit(x,y);down=true;return;
    }
    if(!down)return;
    if((x-sx)*(x-sx)+(y-sy)*(y-sy)>24*24)armed=A::None;
    if(pressed)return;
    down=false;
    const auto which=armed;
    armed=A::None;
    if(which!=A::None&&started==page&&which==hit(x,y))act(which);
}
void World::startTimer(int seconds){
    if(active()){change(P::Timer);phrase.add(words::already);message("A timer is already set");return;}
    duration=clamp(seconds,1,99*60);deadline=now+duration*1000;paused=0;
    change(P::Timer);phrase.add(words::started);
    if(duration>=60){phrase.number(duration/60);phrase.add(duration==60?words::minute:words::minutes);}
}
void World::sayTime(){
    const int m=minutes();
    if(m<0){phrase.add(words::clock);return;}
    phrase.add(words::its);phrase.number(m/60%12?m/60%12:12);
    if(!((m%60)))phrase.add(words::hour);
    else{if(m%60<10)phrase.add(words::oh);phrase.number(m%60);}
    phrase.add(m>=720?words::pm:words::am);
}
void World::sayWeather(){
    if(!weatherFresh()){phrase.add(hw.weather.havePlace?words::weather:words::offline);return;}
    int c=hw.weather.code;
    const int deg=displayTemp(hw.weather.temp,celsius);
    phrase.add(c<=1?words::clear:c<=3?words::cloudy:c<=48?words::fog:
               ((c>=71&&c<=77)||c==85||c==86)?words::snow:c>=95?words::thunder:words::wet);
    phrase.number(deg);phrase.add(words::degrees);
}
void World::advance(int64_t ms){
    now=ms;
    if(now>=nextPaint){dirty=true;nextPaint=now+(page==P::Home?120:hw.note==Note::Recording||hw.mic==Mic::Listening?100:500);}
    if(bannerEnd && now>=bannerEnd){bannerEnd=0;dirty=true;}
    if(rainEnd && now>=rainEnd){rainEnd=0;dirty=true;}
    if(page==P::Record && hw.note==Note::Review)change(P::Review);
    if((page==P::Record || page==P::Review) && hw.note==Note::Error){change(P::Gift);message("Recording unavailable");}
    if(page==P::Review&&hw.note==Note::Idle)change(P::Gift);
    if(hw.net==Link::Place && (page==P::Network||page==P::Weather))change(P::CityChoice);
    if(deadline && now>=deadline){
        deadline=0;paused=0;
        alarmPending=true;
        if(blocked()){
            message("Time is up");
            if(hw.note!=Note::Recording&&hw.note!=Note::Opening&&hw.note!=Note::Saving&&
               hw.note!=Note::Erasing&&page!=P::Review){
                phrase.used=0;phrase.add(words::done);
                alarmPending=false;
            }
        }
    }
    if(alarmPending&&!blocked()){
        alarmPending=false;change(P::Finished);
        phrase.used=0;phrase.add(words::done);
    }
}
void World::command(Command c){
    if(blocked()||c==C::Invalid)return;
    int cmd=int(c);
    if(cmd>int(C::Minutes)&&cmd<=int(C::Minutes)+60){startTimer((cmd-int(C::Minutes))*60);return;}
    switch(c){
    case C::Morning:change(P::Home);phrase.add(words::hello);sayTime();sayWeather();break;
    case C::Time:change(P::Home);sayTime();break;
    case C::Forecast:change(P::Weather);sayWeather();break;
    case C::FiveSeconds:startTimer(5);break;
    case C::Timer:change(P::Timer);break;
    case C::Remaining:{
        change(P::Timer);
        if(!active()){phrase.add(words::none);break;}
        if(paused)phrase.add(words::waiting);
        int s=int((remaining()+999)/1000);
        if(s>=60){phrase.number(s/60);phrase.add(s<120?words::minute:words::minutes);}
        if(s%60){phrase.number(s%60);phrase.add(words::seconds);}
        break;
    }
    case C::Pause:case C::Resume:
        if(!active()){phrase.add(words::none);break;}
        change(P::Timer);if((c==C::Pause && deadline)||(c==C::Resume && paused))act(A::Pause);
        phrase.add(paused?words::waiting:words::started);break;
    case C::Cancel:
        if(!active()){phrase.add(words::none);break;}
        act(A::Cancel);phrase.add(words::cancel);break;
    case C::Finish:if(page==P::Finished)change(P::Home);break;
    case C::Again:startTimer(duration);break;
    case C::Night:change(P::Night);phrase.add(words::dream);break;
    case C::Rain:change(P::Night);rainEnd=now+15*60000;break;
    case C::Silence:rainEnd=0;doRequest(R::Stop);break;
    case C::Message:change(P::Gift);if(hw.hasNote)doRequest(R::Play);else phrase.add(words::noNote);break;
    case C::Louder:act(A::SoundUp);phrase.add(words::louder);break;
    case C::Quieter:act(A::SoundDown);phrase.add(words::softer);break;
    case C::MuteMic:voice=false;phrase.add(words::muted);message("Microphone off");break;
    case C::Dim:act(A::Dim);break;
    case C::Bright:act(A::Bright);break;
    case C::Help:change(P::Help);break;
    case C::Home:change(P::Home);break;
    default:break;
    }
    dirty=true;
}
void World::keyboard(Input of){
    field=of;symbols=false;shift=false;
    const char *text=of==Input::City?city:of==Input::SSID?ssid:"";
    std::snprintf(entry,sizeof entry,"%s",text);
    entrySize=int(std::strlen(entry));change(P::Keyboard);
}
void World::addKey(int code){
    const int limit=field==Input::City?40:field==Input::SSID?32:63;
    if(code>=32 && code<=126 && entrySize<limit){entry[entrySize++]=char(code);entry[entrySize]=0;}
    shift=false;dirty=true;
}
void World::leaveKeyboard(bool accept){
    if(accept){
        if(!entrySize){message("Enter a value first");return;}
        if(field==Input::City && entrySize<3){message("Use three or more characters");return;}
        if(field==Input::Password && entrySize<8){message("Use at least eight characters");return;}
        char *t=field==Input::SSID?ssid:field==Input::Password?password:city;
        const int size=field==Input::SSID?sizeof ssid:field==Input::Password?sizeof password:sizeof city;
        if(field==Input::SSID && std::strcmp(entry,ssid)){
            std::memset(password,0,sizeof password);
            remember=false;knownNetwork=false;
        }
        if(entrySize>=size)return;
        std::memset(t,0,size);std::memcpy(t,entry,entrySize);
    }
    change(P::Network);
    if(accept && field==Input::City){if(hw.online)doRequest(R::Place);else message("Connect Wi-Fi first");}
}


void World::act(Action a){
    dirty=true;
    if(int(a)>=int(A::Key)){if(page==P::Keyboard)addKey(int(a)-int(A::Key));return;}
    switch(a){
    case A::Back:
        if(page==P::Keyboard){leaveKeyboard(false);break;}
        if(page==P::Record||page==P::Review){
            if(hw.note==Note::Saving||hw.note==Note::Recording||hw.note==Note::Opening)break;
            doRequest(R::Discard);change(P::Gift);break;
        }
        if(page==P::Gift)doRequest(R::Stop);
        if(page==P::Network)std::memset(password,0,sizeof(password));
        change(page==P::Erase?P::Gift:page==P::Help?P::Voice:
               page==P::CityChoice||page==P::ConfirmNetwork||page==P::Forget?P::Network:
               page==P::Network||page==P::Voice||page==P::SetTime?P::Settings:P::Home);
        break;
    case A::Cardinal:
        if(hw.playing)doRequest(R::Stop);
        else if(voice)doRequest(R::VoiceOnce);
        else if(minutes()>=0){sayTime();if(weatherFresh())sayWeather();}
        else phrase.add(words::ready);
        break;
    case A::Weather:change(P::Weather);break;
    case A::Timer:change(P::Timer);break;
    case A::Gift:change(P::Gift);break;
    case A::Night:change(P::Night);break;
    case A::Voice:change(P::Voice);break;
    case A::Settings:change(P::Settings);break;
    case A::Clock:editMinute=minutes()<0?720:minutes();change(P::SetTime);break;
    case A::SoundDown:volume=max(0,volume-1);break;
    case A::SoundUp:volume=min(10,volume+1);break;
    case A::Dim:brightness=max(1,brightness-1);break;
    case A::Bright:brightness=min(10,brightness+1);break;
    case A::Flip:flip=!flip;cancelTouch();break;
    case A::Enable:
        if(hw.codec){voice=true;message("Starting local voice controls");}
        else message("Audio chip not found");
        break;
    case A::Disable:voice=false;message("Microphone off");break;
    case A::Listen:if(voice)doRequest(R::VoiceOnce);else change(P::Voice);break;
    case A::VoiceTest:phrase.add(words::ready);break;
    case A::Play:
        if(page==P::Unwrap){wrapped=false;doRequest(R::Unpack);change(P::Gift);}
        else if(page==P::Review)doRequest(R::Demo);
        else if(hw.hasNote)doRequest(R::Play);
        else phrase.add(words::welcome);
        break;
    case A::Stop:doRequest(R::Stop);break;
    case A::Record:if(hw.playing)doRequest(R::Stop);change(P::Record);break;
    case A::ConfirmRecord:if(page==P::Record && hw.codec && hw.store && hw.note==Note::Idle){doRequest(R::Record);hw.note=Note::Opening;}break;
    case A::StopRecording:doRequest(R::Finish);break;
    case A::Keep:if(hw.note==Note::Review)doRequest(R::Keep);break;
    case A::Discard:doRequest(R::Discard);change(P::Gift);break;
    case A::Delete:change(P::Erase);break;
    case A::Erase:doRequest(R::Delete);wrapped=false;change(P::Gift);break;
    case A::Wrap:if(hw.hasNote){doRequest(R::Pack);wrapped=true;change(P::Unwrap);}break;
    case A::Plus:preset=min(5940,preset+60);break;
    case A::Five:preset=min(5940,preset+300);break;
    case A::Minus:preset=max(60,preset-60);break;
    case A::Start:startTimer(preset);break;
    case A::Try:startTimer(5);break;
    case A::Cancel:paused=deadline=0;change(P::Timer);break;
    case A::Pause:
        if(deadline){paused=remaining();deadline=0;}
        else if(paused){deadline=now+paused;paused=0;}
        break;
    case A::Repeat:startTimer(duration);break;
    case A::Done:change(P::Home);break;
    case A::Rain:rainEnd=rainEnd?0:now+900000;break;
    case A::Hour:editMinute=(editMinute+60)%1440;break;
    case A::Ten:editMinute=editMinute/60*60+(editMinute+10)%60;break;
    case A::Minute:editMinute=editMinute/60*60+(editMinute+1)%60;break;
    case A::Half:editMinute=(editMinute+720)%1440;break;
    case A::Apply:manualAt=now;manualMinute=editMinute;change(P::Home);break;
    case A::Manual:manualAt=-1;change(P::Home);break;
    case A::ZoneMinus:case A::ZonePlus:
        if(autoZone)zone=hw.weather.havePlace?hw.weather.offsetSeconds/60:0;
        zone=clamp(zone+(a==A::ZonePlus?15:-15),-720,840);autoZone=false;break;
    case A::ResetZone:autoZone=true;break;
    case A::Network:
        if(hw.net==Link::Place)change(P::CityChoice);else change(P::Network);
        break;
    case A::EnterSSID:keyboard(Input::SSID);break;
    case A::EnterPass:keyboard(Input::Password);break;
    case A::City:keyboard(Input::City);break;
    case A::SaveWifi:remember=!remember;break;
    case A::Connect:
        if(page==P::ConfirmNetwork){doRequest(R::Join);change(P::Network);}
        else if(!ssid[0])keyboard(Input::SSID);
        else if(!password[0]&&!knownNetwork)keyboard(Input::Password);
        else change(P::ConfirmNetwork);
        break;
    case A::Forget:change(P::Forget);break;
    case A::ConfirmForget:
        std::memset(password,0,sizeof password);std::memset(ssid,0,sizeof ssid);
        std::memset(city,0,sizeof city);remember=false;knownNetwork=false;
        doRequest(R::Forget);change(P::Network);break;
    case A::Clear:std::memset(entry,0,sizeof entry);entrySize=0;break;
    case A::Shift:shift=!shift;symbols=false;break;
    case A::Symbols:symbols=!symbols;shift=false;break;
    case A::Space:addKey(' ');break;
    case A::Bksp:if(entrySize)entry[--entrySize]=0;break;
    case A::Next:leaveKeyboard(true);break;
    case A::Units:celsius=!celsius;break;
    case A::Refresh:doRequest(R::Refresh);break;
    case A::SelectCity:
        autoZone=true;manualAt=-1;doRequest(R::Accept);hw.net=Link::Fetching;change(P::Weather);break;
    case A::Another:hw.net=hw.online?Link::Online:Link::Off;keyboard(Input::City);break;
    case A::Help:change(P::Help);break;
    case A::Close:change(P::Home);break;
    default:break;
    }
}
}

