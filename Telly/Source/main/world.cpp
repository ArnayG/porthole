#include "world.hpp"
#include <cstdio>
#include <cstring>

namespace port {
using P=Page; using A=Action; using C=Command; using R=Request;
const char *Station::address(bool alternate,char (&buffer)[96])const{
    constexpr char primary[]="https://ice5.somafm.com/";
    if(!alternate||std::strncmp(url,primary,sizeof(primary)-1)||std::strlen(url)>=sizeof(buffer))return url;
    std::strcpy(buffer,url);
    buffer[sizeof("https://ice")-1]='6';
    return buffer;
}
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
int World::automaticOffset()const{
    const auto &wx=hw.weather;
    if(!wx.havePlace||!std::strcmp(wx.place,homeCity)||!std::strcmp(wx.place,"Stanford, CA"))
        return pacificOffset(hw.epoch);
    return wx.offsetSeconds;
}
int64_t World::localEpoch()const{
    if(!hw.epoch)return 0;
    int off=autoZone?automaticOffset():zone*60;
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
    return page==P::Welcome || page==P::Campus || page==P::Keyboard || page==P::Record || page==P::Review || page==P::Erase ||
           page==P::ConfirmNetwork || page==P::Forget || page==P::Unwrap ||
           hw.note==Note::Saving || hw.note==Note::Erasing;
}
void World::dismissPrompt(){
    promptAt=-1;promptPlayed=false;
    if(page!=P::Timer)return;
    // Also discard queued speech when leaving the spoken duration window.
    // A pending answer must not restart a timer from a different screen.
    if(request==R::VoiceOnce)request=R::None;
    dropAnswer=true;
}
void World::change(P p){
    dismissPrompt();
    timerEditor=false;typing=false;
    if(p==P::Record||p==P::Review||p==P::Teach||p==P::Network||p==P::Gift||p==P::Unwrap)
        radio.stop();
    if(returnGame && p!=P::Finished)returnGame=false;
    if(bedside()&&p!=P::Night&&p!=P::Breathe)rainEnd=0;
    if((page==P::Network || page==P::Keyboard || page==P::ConfirmNetwork) && p!=P::ConfirmNetwork && p!=P::Keyboard && p!=P::Network && p!=P::Forget)
        std::memset(password,0,sizeof password);
    if(page==P::Keyboard && p!=page){std::memset(entry,0,sizeof(entry));entrySize=0;}
    if(page==P::Teach||p==P::Teach){
        takes=0;feedback[0]=0;lesson=Lesson::None;eraseQuestion=false;
    }
    if(p==P::Home && page!=P::Home)pal.rest(now);
    if(p!=P::Home)pawTransition.sampled=-1;
    if(page!=p){
        radio.view=Guide::Dial;
        if(radio.onAir())radio.trackSince=now;
    }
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
        sx=x;sy=y;started=page;armed=hit(x,y);down=true;
        if(page==P::Home && armed==A::Willow){pal.startTouch(now,x,y);dirty=true;}
        if(page==P::PlayGame && armed==A::Steer)game.steer(y);
        if(page==P::PlayGame && (game.kind==Game::Stack||game.kind==Game::Fishing)
           && int(armed)>=int(A::Cell)){
            // A timed catch or drop is judged at contact with the glass.
            act(armed);armed=A::None;
        }
        return;
    }
    if(!down)return;
    if(armed==A::Steer&&page==P::PlayGame){game.steer(y);down=pressed;return;}
    if(page==P::Home&&armed==A::Willow){
        pal.move(clamp(x,0,width-1),clamp(y,0,height-1));dirty=true;
        if(pressed)return;
        down=false;armed=A::None;
        if(x<0||y<0||x>=width||y>=height){pal.heldAt=-1;return;}
        const bool simple=pal.trail<29 && now-pal.heldAt<560;
        const bool report=pal.finishTouch(now,x,y,sx,sy);
        if(report || (simple&&hw.playing))act(A::Willow);
        return;
    }
    // Decide once at lift, using the touch filter's final contact. A drag
    // over a star, the cub or a station row must never also press that target.
    if(!pressed && page==P::Radio && started==page && sy>=57 && sy<245 &&
       radio.view!=Guide::Genres && unsigned(x)<width && unsigned(y)<height){
        const int dx=x-sx,dy=y-sy;
        const int run=dx<0?-dx:dx,drift=dy<0?-dy:dy;
        if(run>=42 && run>drift*3/2){
            cancelTouch();act(dx<0?A::NextStation:A::PrevStation);return;
        }
    }
    if((x-sx)*(x-sx)+(y-sy)*(y-sy)>24*24)armed=A::None;
    if(pressed)return;
    down=false;
    const auto which=armed;
    armed=A::None;
    if(which!=A::None&&started==page&&which==hit(x,y))act(which);
}
void formatTimer(char (&text)[12],int seconds){
    const unsigned s=unsigned(clamp(seconds,0,willow::timer_words::limit));
    if(s>=3600)std::snprintf(text,sizeof text,"%u:%02u:%02u",s/3600,s/60%60,s%60);
    else std::snprintf(text,sizeof text,"%02u:%02u",s/60,s%60);
}
static void sayDuration(Phrase &phrase,int seconds){
    if(seconds<1||seconds>willow::timer_words::limit)return;
    const int h=seconds/3600,m=seconds/60%60,s=seconds%60;
    // Each group uses its own singular/plural recording in Biscuit's voice.
    static_assert(words::hours24-words::hours1==23 && words::minutes59-words::minutes1==58 &&
                  words::seconds59-words::seconds1==58);
    if(h)phrase.add(words::Word(int(words::hours1)+h-1));
    if(m)phrase.add(words::Word(int(words::minutes1)+m-1));
    if(s)phrase.add(words::Word(int(words::seconds1)+s-1));
}
void World::startTimer(int seconds){
    if(active()){change(P::Timer);phrase.add(words::already);message("A timer is already set");return;}
    if(seconds<1||seconds>willow::timer_words::limit){
        change(P::Timer);message("Choose 1 second to 24 hours");return;
    }
    session=Session::Ordinary;
    duration=seconds;deadline=now+1000LL*seconds;paused=0;
    change(P::Timer);
    if(duration==5)phrase.add(words::fiveSec);
    else{
        sayDuration(phrase,duration);
        if(duration>=4)phrase.add(words::startNow);
    }
}
void World::nookTimer(bool study){
    if(active()){change(P::Nook);message("A timer is already set");return;}
    startTimer(study?25*60:5*60);
    session=study?Session::Study:Session::Tea;
    phrase={};phrase.add(study?words::study:words::pauseTea);
    pageAt=now;sipAt=-8000;
    change(P::Nook);
}
void World::sayTime(){
    const int m=minutes();
    if(m<0){phrase.add(words::clock);return;}
    if(m==0||m==720){phrase.add(m==0?words::midnight:words::noon);return;}
    // Each time is spoken as two naturally phrased parts of a sentence.
    phrase.add(words::Word(int(words::clock1)+(m/60+11)%12));
    phrase.add(words::Word(int(m<720?words::timeAM0:words::timePM0)+m%60));
}
void World::sayWeather(){
    if(!weatherFresh()){phrase.add(hw.weather.havePlace?words::weather:words::offline);return;}
    int c=hw.weather.code;
    const int deg=displayTemp(hw.weather.temp,celsius);
    phrase.add(c<=1?words::clear:c<=3?words::cloudy:c<=48?words::fog:
               ((c>=71&&c<=77)||c==85||c==86)?words::snow:c>=95?words::thunder:words::wet);
    if(deg<0)phrase.add(words::minus);
    const int magnitude=deg<0?-deg:deg;
    phrase.add(magnitude>110?words::more:words::Word(int(words::degrees0)+magnitude));
}
void World::welcome(int part){
    if(page!=P::Welcome)change(P::Welcome);
    tour=part;tourAt=now;greeted=false;
    pal.begin(Story::Hello,now);
    targets=0;cancelTouch();dirty=true;nextPaint=now;
}
void World::tourAction(A a){
    if(a==A::Willow&&tour==1){pal.surprise(now);return;}
    if(a==A::TourNext&&tour<4){welcome(tour+1);return;}
    if(a==A::TourBack&&tour>0){welcome(tour-1);return;}
    if(a!=A::Skip&&a!=A::Network&&a!=A::Clock)return;
    // Keep the optional voice message and all other preferences separate.
    giftQueued=false;giftChanged=true;phrase={};
    if(wrapped&&hw.hasNote){change(P::Unwrap);return;}
    change(P::Home);
    if(a==A::Network||a==A::Clock)act(a);
}
void World::advance(int64_t ms){
    now=ms;
    if(page==P::Welcome){
        if(!tour){
            const int age=tourAge();
            if(age>=6100)welcome(1);
            else if(!greeted && age>=1980){
                greeted=true;
                if(age<3650&&hw.codec){phrase={};phrase.holiday=true;phrase.add(words::welcome);}
            }
        }else if(tour==1)pal.step(now);
    }
    // Wait until the question has finished, including the speaker tail,
    // before accepting one answer. Leaving this screen cancels the prompt.
    if(promptAt>=0){
        if(!voice||active()||page!=P::Timer||hw.mic==Mic::Failed||ms-promptAt>6000){
            promptAt=-1;dirty=true;
        }else if(hw.playing)promptPlayed=true;
        else if(promptPlayed&&request==R::None){
            promptAt=-1;dirty=true;doRequest(R::VoiceOnce);
        }
    }
    if(showingReply!=hw.talking()){showingReply=hw.talking();dirty=true;nextPaint=ms;}
    if(radio.wanted){
        if(radio.view==Guide::Song&&!radio.onAir()){radio.view=Guide::Dial;dirty=true;}
        if(radio.feedExpiry&&now>=radio.feedExpiry){radio.forgetTrack();dirty=true;}
        if(radio.sleepAt && now>=radio.sleepAt){radio.stop();dirty=true;}
        else if(!hw.online){radio.stop();message("Radio lost Wi-Fi");}
    }
    if(page==P::Home){
        const bool attending=hw.playing||hw.mic==Mic::Listening;
        // Give the cub a complete quiet interval after a reply. A deliberate
        // gesture while stopping speech still gets its immediate reaction.
        if(attending && !contact)pal.rest(ms);
        if(contact && !attending && pal.scene==Story::Rest)pal.began=ms;
        contact=attending;
        if(!contact)pal.step(ms);
    }else contact=false;
    if(page==P::Teach){
        if(!voice || hw.mic==Mic::Failed)change(P::Voice);
        else if(recording(lesson) && ms-lessonSince>=5600)finishLesson(Answer::NoSpeech);
    }
    if(page==P::PlayGame){
        const auto old=game.stage;const int hide=game.hideAt;
        game.update(ms);
        if(old!=game.stage || (hide && !game.hideAt))dirty=true;
    }
    const bool animating=page==P::PlayGame && game.moving();
    if(now>=nextPaint){
        const bool mascot=page==P::PlayGame && (game.stage==Stage::End || game.stage==Stage::Pause);
        const bool moving=page==P::Home && (pal.holding()||pal.scene!=Story::Rest||hw.playing||hw.mic==Mic::Listening);
        const bool scrolling=radio.onAir()&&(page==P::Home||(page==P::Radio&&radio.player()))&&
            (std::strlen(radio.track.title)>16||std::strlen(radio.track.artist)>19);
        const int period=page==P::Welcome?(!tour?44:tour==1?69:145):animating?48:showingReply?45:scrolling?55:page==P::Radio?
                         (now-radio.tunedAt<200||now-radio.starAt<220?42:radio.player()?92:400):page==P::Breathe?65:page==P::Nook?76:page==P::Teach||page==P::Voice?82:moving?54:page==P::Home?88:page==P::Night?154:
                         page==P::Finished||mascot?78:page==P::Games?125:hw.note==Note::Recording||hw.mic==Mic::Listening?100:500;
        dirty=true;nextPaint=now+period;
    }
    if(bannerEnd && now>=bannerEnd){bannerEnd=0;dirty=true;}
    if(rainEnd && now>=rainEnd){rainEnd=0;dirty=true;}
    if(page==P::Record && hw.note==Note::Review)change(P::Review);
    if((page==P::Record || page==P::Review) && hw.note==Note::Error){change(P::Gift);message("Recording unavailable");}
    if(page==P::Review&&hw.note==Note::Idle)change(P::Gift);
    if(hw.net==Link::Place && (page==P::Network||page==P::Weather))change(P::CityChoice);
    if(deadline && now>=deadline){
        radio.stop();deadline=0;paused=0;
        if(session==Session::Study&&chapters<999)chapters++;
        alarmPending=true;
        if(blocked()){
            message("Time is up");
            if(hw.note!=Note::Recording&&hw.note!=Note::Opening&&hw.note!=Note::Saving&&
               hw.note!=Note::Erasing&&page!=P::Review){
                phrase={};phrase.add(session==Session::Study?words::studyDone:session==Session::Tea?words::backToIt:words::done);
                alarmPending=false;
            }
        }
    }
    if(alarmPending&&!blocked()){
        if(page==P::PlayGame){game.pause();returnGame=true;}
        alarmPending=false;change(P::Finished);
        phrase={};phrase.add(session==Session::Study?words::studyDone:session==Session::Tea?words::backToIt:words::done);
    }
}
void World::command(Command c){
    if(blocked()||page==P::Teach||c==C::Invalid)return;
    if(int seconds=requestedSeconds(c)){startTimer(seconds);return;}
    switch(c){
    case C::Study:nookTimer(true);break;
    case C::Tea:nookTimer(false);break;
    case C::Nook:change(P::Nook);break;
    case C::Breathe:act(A::Breathe);break;
    case C::Morning:change(P::Home);phrase.add(words::hello);sayTime();sayWeather();break;
    case C::Time:change(P::Home);sayTime();break;
    case C::Forecast:change(P::Weather);sayWeather();break;
    case C::TimerLimit:
        change(P::Timer);message("Up to 24 hours");phrase.add(words::tooLong);break;
    case C::AskDuration:case C::RetryDuration:
        change(P::Timer);
        if(active()){message("A timer is already set");phrase.add(words::already);break;}
        if(!voice){message("Choose the time below");break;}
        if(c==C::RetryDuration){
            message("Try a time with units");
            if(now-retryAt<14000)break; // Avoid an open-ended retry loop.
            retryAt=now;
        }
        phrase.add(c==C::AskDuration?words::howLong:words::repeatTime);
        promptAt=now;break;
    case C::Timer:change(P::Timer);break;
    case C::Remaining:{
        change(P::Timer);
        if(!active()){phrase.add(words::none);break;}
        if(paused)phrase.add(words::waiting);
        int s=int((remaining()+999)/1000);
        sayDuration(phrase,s);
        break;
    }
    case C::Pause:case C::Resume:
        if(!active()){phrase.add(words::none);break;}
        change(P::Timer);if((c==C::Pause && deadline)||(c==C::Resume && paused))act(A::Pause);
        phrase.add(paused?words::waiting:words::started);break;
    case C::Cancel:
        if(page==P::Finished){doRequest(R::Stop);act(A::Done);break;}
        if(!active()){
            if(page==P::Timer){
                doRequest(R::Stop);change(P::Home);message("Timer closed");
            }else phrase.add(words::none);
            break;
        }
        // Stop only the named activity. A timer can run behind rain,
        // a game or a breathing round. Keep that foreground where it is.
        if(page==P::Timer||page==P::Nook)act(A::Cancel);
        else{
            paused=deadline=0;session=Session::Ordinary;
            message("Timer cancelled");
        }
        phrase.add(words::cancel);break;
    case C::Finish:if(page==P::Finished)act(A::Done);break;
    case C::Again:
        if(duration>0)startTimer(duration);
        else command(C::AskDuration);
        break;
    case C::Night:change(P::Night);phrase.add(words::dream);break;
    case C::PlayRadio:
        if(!radio.wanted){act(A::Radio);act(A::AirPlay);}
        break;
    case C::StopRadio:act(A::AirStop);break;
    case C::NextStation:case C::PrevStation:
        if(radio.wanted){
            if(page==P::Radio&&radio.player())cancelTouch();
            radio.step(c==C::NextStation?1:-1,now);
            dirty=true;nextPaint=now;
            if(page!=P::Radio)message(radio.station().name);
        }
        break;
    case C::RadioSleep:
        if(radio.wanted){
            radio.nap=0;radio.sleep(now);message("Radio off in 15 min");
        }
        break;
    case C::Rain:radio.stop();change(P::Night);rainEnd=now+15*60000;break;
    case C::Missed:
        if(voice)message(page==P::Timer?"Try a number and a unit":"Missed that. Try again?");
        break;
    case C::StopRain:
        rainEnd=0;message("Rain off");break;
    case C::StopBreathing:
        if(page==P::Breathe)change(fromBreath);
        message("Breathing stopped");break;
    case C::Stop:
        if(radio.wanted){act(A::AirStop);break;}
        if(page==P::Finished){doRequest(R::Stop);act(A::Done);break;}
        if(page==P::Breathe){command(C::StopBreathing);break;}
        if(rainEnd){command(C::StopRain);break;}
        if(page==P::PlayGame&&game.stage==Stage::Play){game.pause();dirty=true;break;}
        if(active()){command(C::Cancel);break;}
        if(page==P::Timer)change(P::Home);
        doRequest(R::Stop);message("Stopped");break;
    case C::Silence:radio.stop();rainEnd=0;doRequest(R::Stop);break;
    case C::Message:change(P::Gift);if(hw.hasNote)doRequest(R::Play);else phrase.add(words::noNote);break;
    case C::Louder:case C::Quieter:
        act(c==C::Louder?A::SoundUp:A::SoundDown);
        if(!radio.wanted)phrase.add(c==C::Louder?words::louder:words::softer);
        else if(page!=P::Radio){
            char display[20];std::snprintf(display,sizeof display,"Volume %d",volume);
            message(display);
        }
        break;
    case C::MuteMic:chooseVoice(false);phrase.add(words::muted);message("Microphone off");break;
    case C::Dim:act(A::Dim);break;
    case C::Bright:act(A::Bright);break;
    case C::Help:change(P::Help);break;
    case C::Home:change(P::Home);break;
    default:break;
    }
    dirty=true;
}
void World::finishLesson(Answer a){
    if(page!=Page::Teach||lesson==Lesson::None)return;
    const char* result="Try again";
    if(a==Answer::Good){
        switch(lesson){
        case Lesson::First:takes=1;result="Got it. Same phrase once more.";break;
        case Lesson::Second:takes=2;result="A match! Try it before saving.";break;
        case Lesson::Save:takes=0;hw.learned=true;result="Saved on this TV.";break;
        case Lesson::Forget:takes=0;hw.learned=false;result="Personal phrase removed.";break;
        default:result="I heard you.";break;
        }
    }else if(a==Answer::Default)result="Heard Hi, Telly!";
    else if(a==Answer::Personal)result="Your phrase matched!";
    else if(a==Answer::Different)result=lesson==Lesson::Second?"Different sounds. Retry take two.":"No match. Try a little closer.";
    else if(a==Answer::NoSpeech)result="Too quiet. Try a little closer.";
    else if(a==Answer::Failed)result="Could not save that change.";
    std::snprintf(feedback,sizeof feedback,"%s",result);
    lesson=Lesson::None;dirty=true;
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
    if(page==P::Welcome){tourAction(a);return;}
    if(int(a)>=int(A::Pick)&&int(a)<int(A::Digit)){
        if(page!=P::Radio)return;
        if(radio.view==Guide::Genres){
            int i=int(a)-int(A::Genre);
            if(unsigned(i)>=genreCount)return;
            radio.view=Guide::All;radio.onlyFavorites=false;radio.sheet=i;
        }else if(radio.view==Guide::All||radio.view==Guide::Favorites){
            const bool save=int(a)>=int(A::Save);
            int i=int(a)-int(save?A::Save:A::Pick);
            if(unsigned(i)>=perPage)return;
            int id=radio.row(i);
            if(!Tuner::bit(id))return;
            if(save){
                radio.star(id,now);nextPaint=now;
            }else{
                radio.tune(id,radio.view==Guide::Favorites,now,id<radio.selected?-1:1);
                radio.view=Guide::Dial;
            }
        }
        targets=0;cancelTouch();return;
    }
    if(int(a)>=int(A::Key)){if(page==P::Keyboard)addKey(int(a)-int(A::Key));return;}
    if(int(a)>=int(A::Cell)){if(page==P::PlayGame)game.press(int(a)-int(A::Cell));return;}
    if(int(a)>=int(A::Digit)&&int(a)<int(A::Digit)+10){
        if(!timerEditor)return;
        const int v=(typing?timerParts[part]*10:0)+int(a)-int(A::Digit);
        if(v>(part?59:24)){message(part?"Use 00 to 59":"Use 00 to 24");typing=false;return;}
        bannerEnd=0;timerParts[part]=v;
        if(typing||v>(part?5:2)){typing=false;if(part<2)++part;}
        else typing=true;
        return;
    }
    switch(a){
    case A::Back:
        if(timerEditor){change(P::Timer);break;}
        if(page==P::Radio){
            if(radio.view==Guide::Dial)change(fromRadio);
            else{
                radio.view=radio.view==Guide::Genres&&!radio.genresFromDial?Guide::All:Guide::Dial;
                if(radio.onAir())radio.trackSince=now;
                targets=0;cancelTouch();bannerEnd=0;
            }
            break;
        }
        if(page==P::Voice){change(fromVoice);break;}
        if(page==P::Breathe){change(fromBreath);break;}
        if(page==P::PlayGame){change(P::Games);break;}
        if(page==P::Teach){
            if(lesson!=Lesson::Save&&lesson!=Lesson::Forget)change(P::Voice);
            break;
        }
        if(page==P::Finished && returnGame){change(P::PlayGame);break;}
        if(page==P::Keyboard){leaveKeyboard(false);break;}
        if(page==P::Record||page==P::Review){
            if(hw.note==Note::Saving||hw.note==Note::Recording||hw.note==Note::Opening)break;
            doRequest(R::Discard);change(P::Gift);break;
        }
        if(page==P::Gift)doRequest(R::Stop);
        if(page==P::Network)std::memset(password,0,sizeof(password));
        change(page==P::Erase?P::Gift:page==P::Help?P::Voice:page==P::Campus?P::Network:
               page==P::CityChoice||page==P::ConfirmNetwork||page==P::Forget?P::Network:
               page==P::Network||page==P::SetTime?P::Settings:P::Home);
        break;
    case A::Willow:
        if(hw.playing)doRequest(R::Stop);
        else if(voice)doRequest(R::VoiceOnce);
        else if(minutes()>=0){sayTime();if(weatherFresh())sayWeather();}
        else phrase.add(words::ready);
        break;
    case A::Nook:change(P::Nook);break;
    case A::Study:nookTimer(true);break;
    case A::Tea:nookTimer(false);break;
    case A::Breathe:
        if(page!=P::Breathe)fromBreath=page==P::Night?P::Night:page==P::Nook?P::Nook:P::Home;
        breathAt=now;change(P::Breathe);break;
    case A::PageTurn:pageAt=now;sipAt=-8000;break;
    case A::Cocoa:if(now-sipAt>4500)sipAt=now;break;
    case A::Weather:change(P::Weather);break;
    case A::Timer:change(P::Timer);break;
    case A::GiftMode:
        if(page==P::Settings){giftQueued=!giftQueued;giftChanged=true;}
        break;
    case A::Gift:change(P::Gift);break;
    case A::Games:change(P::Games);break;
    case A::Fishing:case A::Stack:case A::Trail:
        game.select(a==A::Fishing?Game::Fishing:a==A::Stack?Game::Stack:Game::Trail);
        change(P::PlayGame);break;
    case A::Flight:case A::Pairs:case A::Lights:
        game.select(a==A::Flight?Game::Flight:a==A::Pairs?Game::Pairs:Game::Lights);
        change(P::PlayGame);break;
    case A::GameStart:case A::GameNext:
        game.begin(now,a==A::GameNext);nextPaint=now;break;
    case A::GamePause:game.pause();break;
    case A::GameResume:game.resume(now);nextPaint=now;break;
    case A::GameHint:game.hint=game.kind==Game::Trail?game.route():Arcade::suggest(game.lit);break;
    case A::GameReset:
        if(game.kind==Game::Trail)game.resetTrail();
        else{game.lit=game.start;game.steps=0;game.hint=-1;}
        break;
    case A::Steer:break;
    case A::Radio:
        if(page!=P::Radio)fromRadio=page==P::Settings||page==P::Games||page==P::Night?page:P::Home;
        change(P::Radio);break;
    case A::NowPlaying:
        if(page==P::Home&&radio.onAir()&&!active()){
            fromRadio=P::Home;change(P::Radio);
        }
        if(page==P::Radio&&radio.player()&&radio.onAir()){
            radio.view=radio.view==Guide::Song?Guide::Dial:Guide::Song;
            radio.trackSince=now;
            targets=0;cancelTouch();bannerEnd=0;nextPaint=now;
        }
        break;
    case A::AllStations:case A::Favorites:
        if(a==A::AllStations)radio.onlyFavorites=false;
        radio.browse(a==A::Favorites?Guide::Favorites:Guide::All);
        bannerEnd=0;targets=0;cancelTouch();break;
    case A::Genres:
        radio.genresFromDial=radio.player();
        if(radio.genresFromDial)radio.sheet=radio.selected/perPage;
        radio.view=Guide::Genres;targets=0;cancelTouch();break;
    case A::Star:
        radio.star(radio.selected,now);nextPaint=now;break;
    case A::PrevStation:case A::NextStation:
        if(page==P::Radio&&!radio.player()){
            radio.turn(a==A::NextStation?1:-1);targets=0;
        }else{
            radio.step(a==A::NextStation?1:-1,now);
            if(radio.onlyFavorites && radio.count()==1)message("One favorite. Tap Stations for all.");
        }
        nextPaint=now;break;
    case A::AirStop:
        if(radio.wanted){radio.stop();message("Radio off");}
        break;
    case A::AirPlay:
        if(radio.wanted){radio.stop();break;}
        if(!hw.codec){message("Speaker unavailable");break;}
        if(!hw.online){change(P::Network);break;}
        if(hw.epoch<1609459200){message("Waiting for network time");break;}
        rainEnd=0;radio.start();if(volume==0)message("Volume is zero");break;
    case A::AirNap:
        if(radio.wanted)radio.sleep(now);else message("Start the radio first");
        break;
    case A::Night:change(P::Night);break;
    case A::Voice:
        fromVoice=page==P::Radio||page==P::Home?page:P::Settings;
        change(P::Voice);break;
    case A::Sense:if(page==P::Voice)sensitivity=(sensitivity+1)%3;break;
    case A::Teach:
        if(page==P::Voice&&voice&&hw.codec)change(P::Teach);
        break;
    case A::TryWake:case A::Take:case A::KeepWake:case A::ForgetWake:
        if(page!=P::Teach||!voice||lesson!=Lesson::None)break;
        if(hw.mic==Mic::Starting||hw.playing){message("Wait for Telly");break;}
        if(a==A::ForgetWake){
            if(!hw.learned)break;
            if(!eraseQuestion){eraseQuestion=true;break;}
            eraseQuestion=false;lesson=Lesson::Forget;
        }
        else if(a==A::TryWake)lesson=Lesson::Check;
        else if(!hw.learnAvailable){message("Practice only");break;}
        else if(a==A::Take && takes<2)lesson=takes?Lesson::Second:Lesson::First;
        else if(a==A::KeepWake && takes==2)lesson=Lesson::Save;
        else break;
        feedback[0]=0;lessonSince=now;break;
    case A::CancelWake:
        if(page==P::Teach&&lesson!=Lesson::Save&&lesson!=Lesson::Forget){
            if(lesson==Lesson::None&&!eraseQuestion)takes=0;
            lesson=Lesson::None;feedback[0]=0;eraseQuestion=false;
        }break;
    case A::Settings:change(P::Settings);break;
    case A::Clock:editMinute=minutes()<0?720:minutes();change(P::SetTime);break;
    case A::SoundDown:volume=max(0,volume-1);break;
    case A::SoundUp:volume=min(10,volume+1);break;
    case A::Dim:brightness=max(1,brightness-1);break;
    case A::Bright:brightness=min(10,brightness+1);break;
    case A::Flip:flip=!flip;cancelTouch();break;
    case A::Enable:
        if(hw.codec && hw.mic!=Mic::Failed){chooseVoice(true);message("Voice on. I'll remember.");}
        else if(hw.codec)message("Voice unavailable. Use touch.");
        else message("Audio chip not found");
        break;
    case A::Disable:chooseVoice(false);message("Microphone off");break;
    case A::Listen:
        // An explicit request to dictate a time leaves the radio-only
        // vocabulary. Tapping the radio cub keeps the station running.
        if(page==P::Timer)radio.stop();
        promptAt=-1;if(voice)doRequest(R::VoiceOnce);else act(A::Voice);break;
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
    case A::Wrap:if(hw.hasNote){chooseVoice(false);doRequest(R::Pack);wrapped=true;change(P::Unwrap);}break;
    case A::EditTimer:
        if(active())break;
        change(P::Timer);timerEditor=true;part=1;
        timerParts[0]=preset/3600;timerParts[1]=preset/60%60;timerParts[2]=preset%60;
        if(hw.playing)doRequest(R::Stop);
        break;
    case A::TimerHours:case A::TimerMinutes:case A::TimerSeconds:
        part=int(a)-int(A::TimerHours);typing=false;bannerEnd=0;break;
    case A::ClearTimer:
        timerParts[0]=timerParts[1]=timerParts[2]=0;part=1;typing=false;bannerEnd=0;break;
    case A::ExactStart:{
        int s=timerParts[0]*3600+timerParts[1]*60+timerParts[2];
        if(s<1||s>willow::timer_words::limit){message(s?"Up to 24 hours":"Set a time first");break;}
        preset=s;startTimer(preset);break;
    }
    case A::Plus:dismissPrompt();preset=min(willow::timer_words::limit,preset+60);break;
    case A::Five:dismissPrompt();preset=min(willow::timer_words::limit,preset+300);break;
    case A::Minus:dismissPrompt();preset=max(1,preset-60);break;
    case A::Start:startTimer(preset);break;
    case A::Try:startTimer(5);break;
    case A::Cancel:paused=deadline=0;session=Session::Ordinary;change(page==P::Nook?P::Nook:P::Timer);break;
    case A::Pause:
        if(deadline){paused=remaining();deadline=0;}
        else if(paused){deadline=now+paused;paused=0;}
        break;
    case A::Repeat:startTimer(duration);break;
    case A::Done:change(returnGame?P::PlayGame:P::Home);break;
    case A::Rain:radio.stop();rainEnd=rainEnd?0:now+900000;break;
    case A::Hour:editMinute=(editMinute+60)%1440;break;
    case A::Ten:editMinute=editMinute/60*60+(editMinute+10)%60;break;
    case A::Minute:editMinute=editMinute/60*60+(editMinute+1)%60;break;
    case A::Half:editMinute=(editMinute+720)%1440;break;
    case A::Apply:manualAt=now;manualMinute=editMinute;change(P::Home);break;
    case A::Manual:manualAt=-1;change(P::Home);break;
    case A::ZoneMinus:case A::ZonePlus:
        if(autoZone)zone=automaticOffset()/60;
        zone=clamp(zone+(a==A::ZonePlus?15:-15),-720,840);autoZone=false;break;
    case A::ResetZone:autoZone=true;break;
    case A::Network:
        if(hw.net==Link::Place)change(P::CityChoice);else change(P::Network);
        break;
    case A::EnterSSID:keyboard(Input::SSID);break;
    case A::EnterPass:
        if(!std::strcmp(ssid,"Stanford"))act(A::Campus);
        else keyboard(Input::Password);
        break;
    case A::Campus:
        rememberCampus=hw.savedWifi && knownNetwork && !std::strcmp(ssid,"Stanford");
        change(P::Campus);break;
    case A::CampusRemember:rememberCampus=!rememberCampus;break;
    case A::CampusConnect:
        if(page==P::Campus){
            std::memset(password,0,sizeof password);
            doRequest(R::CampusJoin);change(P::Network);
        }
        break;
    case A::City:keyboard(Input::City);break;
    case A::SaveWifi:remember=!remember;break;
    case A::Connect:
        if(page==P::ConfirmNetwork){doRequest(R::Join);change(P::Network);}
        else if(!ssid[0])keyboard(Input::SSID);
        else if(!std::strcmp(ssid,"Stanford"))act(A::Campus);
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
        doRequest(R::Accept);hw.net=Link::Fetching;change(P::Weather);break;
    case A::Another:hw.net=hw.online?Link::Online:Link::Off;keyboard(Input::City);break;
    case A::Help:change(P::Help);break;
    case A::Close:change(P::Home);break;
    default:break;
    }
}
}

