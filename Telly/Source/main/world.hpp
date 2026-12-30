#pragma once
#include <cstddef>
#include <cstdint>
#include "words.hpp"
#include "games.hpp"
#include "stations.hpp"
#include "region.hpp"
#include "pose.hpp"
#include "timer_words.hpp"

namespace port {
constexpr int width=480,height=320,framePixels=width*height;
constexpr int min(int a,int b){return a<b?a:b;}
constexpr int max(int a,int b){return a>b?a:b;}
constexpr int clamp(int n,int low,int high){return max(low,min(high,n));}
struct Point {int x,y;};
using Color=uint16_t;

enum class Page { Home,Timer,Finished,Weather,Gift,Unwrap,Night,Settings,Voice,SetTime,
                  Record,Review,Erase,Network,Keyboard,ConfirmNetwork,Forget,CityChoice,Help,Games,PlayGame,Campus,Teach,Nook,Breathe,Radio,Welcome };
enum class Action : int { None,Back,Weather,Timer,Gift,Night,Voice,Settings,Clock,SoundDown,
 SoundUp,Dim,Bright,Flip,Enable,Disable,Play,Record,ConfirmRecord,StopRecording,Keep,Discard,
 Delete,Erase,Wrap,Listen,Plus,Minus,Five,Start,Try,Cancel,Pause,Repeat,Done,Rain,
 Hour,Minute,Ten,Half,Apply,Manual,Network,EnterSSID,EnterPass,City,Connect,Forget,
 ConfirmForget,Clear,Shift,Symbols,Space,Bksp,Next,Units,Refresh,SelectCity,Another,Skip,
 Help,VoiceTest,Stop,SaveWifi,ZoneMinus,ZonePlus,ResetZone,Close,Willow,Games,Flight,Pairs,Lights,GameStart,GamePause,GameResume,GameReset,GameHint,GameNext,Steer,Campus,CampusConnect,CampusRemember,Teach,Sense,TryWake,Take,KeepWake,ForgetWake,CancelWake,Nook,Study,Tea,Breathe,PageTurn,Cocoa,Fishing,Stack,Trail,Radio,AirPlay,AirNap,PrevStation,NextStation,Star,AllStations,Favorites,Genres,EditTimer,TimerHours,TimerMinutes,TimerSeconds,ClearTimer,ExactStart,AirStop,NowPlaying,GiftMode,TourNext,TourBack,Pick=200,Save=210,Genre=220,Digit=400,Cell=500,Key=1000 };
enum class Session : uint8_t { Ordinary, Study, Tea };
enum class Input { SSID,Password,City };
enum class Link { Off,Joining,Clock,Geocoding,Place,Fetching,Online,NoWifi,NoTime,NoCity,Error };
enum class Lesson : uint8_t { None, First, Second, Check, Save, Forget, Reset, Clear };
enum class Answer : uint8_t { None, Good, Different, NoSpeech, Failed, Default, Personal };
inline bool recording(Lesson l){return l==Lesson::First||l==Lesson::Second||l==Lesson::Check;}
enum class Mic { Off,Starting,Waiting,Listening,Failed };
enum class Note { Idle,Opening,Recording,Review,Saving,Erasing,Error };
enum class Request { None, Record, Finish, Keep, Discard, Delete, Pack, Unpack, Play, Demo, Stop,
                      VoiceOnce,Join,CampusJoin,Place,Accept,Refresh,Forget };
enum class Command : int { Invalid=0,Time=1,Forecast,Timer,Remaining,Pause,Resume,Cancel,Again,Finish,
  Morning,Night,Rain,Silence,Message,Home,Louder,Quieter,MuteMic,Dim,Bright,Help,Study,Tea,Breathe,Nook,
  AskDuration,RetryDuration,TimerLimit,Stop,StopRain=220,StopBreathing,Missed,StopRadio,PlayRadio,NextStation,PrevStation,RadioSleep,Duration=1000 };
// Even after a wake word, the broadcast cannot start a timer, read a note
// or change settings. Touch actions remain independent of this voice gate.
constexpr bool duringRadio(Command c){
    using C=Command;
    return c==C::StopRadio||c==C::Stop||c==C::Silence||c==C::MuteMic||
           c==C::NextStation||c==C::PrevStation||c==C::RadioSleep||
           c==C::Louder||c==C::Quieter;
}
constexpr Command timerCommand(int value){
    using namespace willow::timer_words;
    return value==ask?Command::AskDuration:
           value==unclear?Command::RetryDuration:
           value==tooLong||value>limit?Command::TimerLimit:
           value>0?Command(int(Command::Duration)+value):Command::Invalid;
}
constexpr int requestedSeconds(Command c){
    return int(c)>int(Command::Duration)&&int(c)<=int(Command::Duration)+willow::timer_words::limit?
           int(c)-int(Command::Duration):0;
}
void formatTimer(char (&text)[12],int seconds);
struct Phrase {
 words::Word ids[18]{};
 uint8_t used=0;
 bool holiday=false;
 bool rings()const{return used&&(ids[0]==words::done||ids[0]==words::studyDone||ids[0]==words::backToIt);}
 void add(words::Word word){if(used<sizeof(ids)/sizeof(ids[0]))ids[used++]=word;}
};
struct Weather {
 bool ready=false,havePlace=false;
 int temp=0,code=0,hi=0,lo=0;
 int offsetSeconds=0;
 int upcoming[4]{},hours[4]{},codes[4]{};
 int64_t sampled=0;
 char place[42]{},candidate[64]{};
};
struct Hardware {
 bool learned=false,learnAvailable=true,practiceOnly=false,voiceSaveFailed=false;
 int signal=0;
 bool touch=false,codec=false,online=false,store=false,savedWifi=false,hasNote=false,playing=false;
 Mic mic=Mic::Off;
 Note note=Note::Idle;
 Link net=Link::Off;
 char station[18]{};
 Weather weather;
 // Negative outside Willow's own speech. Silence between syllables is zero.
 int recorded=0,peak=0,speech=-1;
 bool talking()const{return playing && speech>=0;}
 int64_t epoch=0;
};
struct Target {Action action;int x,y,w,h;};
struct World {
 Hardware hw;
 Arcade game;
 Tuner radio;
 Page fromRadio=Page::Settings,fromVoice=Page::Settings;
 Companion pal;
 motion::PawTransition pawTransition;
 Session session=Session::Ordinary;
 int chapters=0;
 Page fromBreath=Page::Nook;
 int64_t breathAt=0,pageAt=-4000,sipAt=-8000;
 int breathMillis()const{return int(now<breathAt?0:now-breathAt>=60000?60000:now-breathAt);}
 bool bedside()const{return page==Page::Night||(page==Page::Breathe&&fromBreath==Page::Night);}
 void nookTimer(bool study);
 int sensitivity=1,takes=0;
 Lesson lesson=Lesson::None;
 bool eraseQuestion=false;
 int64_t lessonSince=0;
 char feedback[64]{};
 void finishLesson(Answer a);
 bool returnGame=false,contact=false,showingReply=false;
 Page page=Page::Home;
 bool down=false,flip=false,dirty=true,voice=false,celsius=false,wrapped=false;
 // Only deliberate choices change the permission to resume on power-up.
 // Pausing input for a reply, setup or a recording is temporary.
 bool voiceChanged=false;
 void chooseVoice(bool on){voice=on;voiceChanged=true;dirty=true;}
 // Opening the present never consumes it. Only a deliberate exit does.
 bool giftQueued=false,giftChanged=false,greeted=false;
 int tour=0;
 int64_t tourAt=-1;
 int tourAge()const{return tourAt<0?0:int((now-tourAt)%86400000);}
 void welcome(int part=0);
 void tourAction(Action a);
 int brightness=8,volume=5;
 int64_t now=0,nextPaint=0,deadline=0,paused=0,rainEnd=0,manualAt=-1;
 bool timerEditor=false,typing=false;
 int timerParts[3]{},part=1;
 int64_t promptAt=-1;
 bool promptPlayed=false,dropAnswer=false;
 void dismissPrompt();
 int64_t retryAt=-60000;
 int preset=180,duration=0,manualMinute=720,editMinute=720,zone=-480;
 bool autoZone=true,alarmPending=false;
 Request request=Request::None;
 Phrase phrase;
 char banner[72]{};
 int64_t bannerEnd=0;
 Input field=Input::SSID;
 char ssid[33]{},password[64]{},city[41]{},entry[64]{};
 bool shift=false,symbols=false,remember=false,knownNetwork=false,rememberCampus=false;
 int entrySize=0;
 Target buttons[64]{};
 int targets=0;
 int sx=0,sy=0;
 Action armed=Action::None;
 Page started=Page::Home;
 bool active()const{return deadline||paused;}
 int64_t remaining()const{return deadline?(deadline>now?deadline-now:0):paused;}
 int minutes()const;
 int automaticOffset()const;
 int64_t localEpoch()const;
 bool weatherFresh()const;
 bool blocked()const;
 void advance(int64_t ms);
 void change(Page p);
 void message(const char *str);
 void touch(bool pressed,int x,int y);
 void cancelTouch(){armed=Action::None;down=false;pal.heldAt=-1;}
 void act(Action a);
 void command(Command cmd);
 void sayTime();
 void sayWeather();
 void startTimer(int seconds);
 void keyboard(Input of);
 void leaveKeyboard(bool accept);
 void addKey(int code);
 void doRequest(Request r){request=r;}
 Action hit(int x,int y)const;
};
const char* condition(int code);
int displayTemp(int c,bool celsius);
const char *netText(Link link);
const char* keyRow(bool symbols,bool shift,int row);
void paint(World &w,const uint8_t *art,Color *pixels);
}

