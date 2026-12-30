#include "world.hpp"
#include "atlas.hpp"
#include "touch_filter.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <random>
#include <vector>
using namespace port;
using A=Action;using P=Page;
static Color pixels[framePixels];
static std::vector<uint8_t> art(atlas::bytes);
static World w;
static void show(const char* name=nullptr){
    paint(w,art.data(),pixels);
    for(int i=0;i<w.targets;i++){
        const auto &a=w.buttons[i];
        assert(a.x>=0&&a.y>=0&&a.w>0&&a.h>0&&a.x+a.w<=480&&a.y+a.h<=320);
        assert(w.hit(a.x+a.w/2,a.y+a.h/2)==a.action);
        for(int j=0;j<i;j++){
            const auto &b=w.buttons[j];
            bool clear=a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h;
            if(!clear)std::fprintf(stderr,"Overlapping targets page=%d actions=%d,%d\n",int(w.page),int(a.action),int(b.action));
            assert(clear);
        }
    }
    if(!name)return;
    char path[128];std::snprintf(path,sizeof path,"checks/%s.raw",name);
    auto f=std::fopen(path,"wb");assert(f);assert(std::fwrite(pixels,2,framePixels,f)==framePixels);std::fclose(f);
}
static void tap(A a){
    show();
    for(int i=0;i<w.targets;i++){
        const auto &b=w.buttons[i];if(b.action!=a)continue;
        int x=b.x+b.w/2,y=b.y+b.h/2;
        if(a==A::Willow){x=73;y=116;}
        w.touch(true,x,y);w.touch(false,x,y);w.advance(w.now+153);return;
    }
    std::fprintf(stderr,"Missing action %d page %d\n",int(a),int(w.page));std::abort();
}
static void keys(const char *text){for(;*text;++text)tap(A(int(A::Key)+*text));}
int main(){
    Phrase bounds;
    for(int i=0;i<100;++i)bounds.add(words::welcome);
    assert(bounds.used==18 && bounds.ids[17]==words::welcome);
    auto f=std::fopen("main/art.bin","rb");assert(f);assert(std::fread(art.data(),1,art.size(),f)==art.size());std::fclose(f);
    w.hw.codec=w.hw.touch=w.hw.store=true;
    w.advance(0);show("First-boot");assert(!w.voice&&!w.hw.online&&w.minutes()<0);
    tap(A::Willow);assert(w.phrase.used && w.phrase.ids[0]==words::ready);w.phrase.used=0;
    w.now=2030;show("Blink");
    w.now=2720;w.hw.playing=true;show("Speaking");w.hw.playing=false;
    tap(A::Clock);show("Set-time");tap(A::Hour);tap(A::Ten);tap(A::Half);tap(A::Apply);
    assert(w.page==P::Home&&w.minutes()==70);
    tap(A::Timer);show("Set-timer");tap(A::Try);tap(A::Back);tap(A::Settings);tap(A::Gift);
    assert(w.active()&&w.page==P::Gift);w.advance(w.now+5300);
    assert(w.page==P::Finished&&!w.active());show("Finished");
    tap(A::Repeat);tap(A::Pause);assert(w.paused>0);auto r=w.remaining();
    w.advance(w.now+355000);assert(r==w.remaining());tap(A::Pause);tap(A::Cancel);
    w.phrase.used=0;w.command(timerCommand(180));assert(w.duration==180&&w.active());show("Timer");
    w.command(Command::Pause);assert(w.paused);w.command(Command::Resume);assert(w.deadline);
    w.command(Command::Cancel);assert(!w.active());tap(A::Back);
    tap(A::Games);show("Games");
    tap(A::Flight);show("Star-flight");tap(A::GameStart);
    show();assert(w.hit(86,155)==A::Steer);
    w.touch(true,287,180);w.touch(true,415,244);w.touch(false,415,180);
    assert(w.game.goal==180);
    for(int j=0;j<38;++j)w.advance(w.now+65);
    assert(w.game.score>0);show("Flying");
    tap(A::GamePause);show("Flight-pause");
    int stopped=w.game.elapsed;w.advance(w.now+9900);
    assert(w.game.elapsed==stopped);tap(A::GameResume);
    for(int i=0;i<145;i++)w.advance(w.now+220);
    assert(w.game.stage==Stage::End);show("Flight-score");tap(A::Back);
    tap(A::Pairs);show("Snow-pairs");tap(A::GameStart);
    int positions[6][2]{},counts[6]{};
    for(int i=0;i<12;i++)positions[int(w.game.cards[i])][counts[int(w.game.cards[i])]++]=i;
    auto card=[&](int i){return A(int(A::Cell)+i);};
    for(int i=0;i<6;i++)assert(counts[i]==2);
    tap(card(positions[0][0]));tap(card(positions[1][0]));assert(w.game.hideAt);
    tap(card(positions[1][1]));assert(w.game.steps==1);
    w.advance(w.now+920);assert(w.game.first==-1 && w.game.second==-1);
    for(int i=0;i<6;i++){
        tap(card(positions[i][0]));
        if(i==3)show("Matching");
        tap(card(positions[i][1]));
    }
    w.advance(w.now+900);assert(w.game.stage==Stage::End&&w.game.fewest==7);
    show("Pairs-score");tap(A::Back);tap(A::Lights);show("Cabin-lights");tap(A::GameStart);
    for(int i=1;i<=8;i++){
        assert(w.game.round==i && w.game.lit!=Arcade::all);
        if(i==3){tap(A::GameHint);show("Hint");tap(A::GameReset);assert(w.game.hint==-1);}
        if(i==4)show("Windows");
        for(int j=0;j<i;j++){
            tap(A::GameHint);assert(w.game.hint>=0);
            tap(card(w.game.hint));
        }
        assert(w.game.lit==Arcade::all);w.advance(w.now+1100);
        assert(w.game.stage==Stage::End);
        if(i<8)tap(A::GameNext);
    }
    show("Cabins-score");tap(A::Back);
    tap(A::Fishing);show("Ice-fishing");tap(A::GameStart);tap(card(w.game.fish));assert(w.game.score==1);
    int good=1;
    while(w.game.stage==Stage::Play){
        w.advance(w.now+82);
        if(w.game.fish>=0 && w.game.elapsed-w.game.surface>180){
            if(w.game.elapsed>2800&&w.game.mitten>=0 && good==7){
                show("Fishing");int prior=w.game.score;tap(card(w.game.mitten));assert(w.game.score==prior-1);++good;
            }else{tap(card(w.game.fish));++good;}
        }
        if(good==3){tap(A::GamePause);int t=w.game.elapsed;w.advance(w.now+3000);
            assert(t==w.game.elapsed);tap(A::GameResume);++good;}
    }
    assert(w.game.score>20&&w.game.bestFish==w.game.score);
    w.advance(w.now+900);show("Fishing-score");tap(A::Back);
    tap(A::Stack);show("Snow-stack");tap(A::GameStart);
    tap(A::Cell);assert(w.game.score==1);w.advance(w.now+180);tap(A::Cell);assert(w.game.stage==Stage::Reward);w.advance(w.now+900);assert(w.game.stage==Stage::End);
    tap(A::GameStart);
    for(int layer=0;layer<Arcade::summit;layer++){
        int tries=0;
        while(std::abs(w.game.blockX()-w.game.shelves[w.game.score].x)>(layer==2?32:10)){
            assert(++tries<180);w.advance(w.now+25);
        }
        tap(A::Cell);
        if(layer==7){w.advance(w.now+290);show("Stacking");}
        assert(w.game.score==layer+1);
    }
    assert(w.game.shelves[20].width>=138 && w.game.cleanDrops==19 && w.game.bestStack==20);
    w.advance(w.now+900);show("Stack-score");tap(A::Back);
    tap(A::Trail);show("Ice-trail");tap(A::GameStart);
    for(int i=1;i<=Arcade::levels;i++){
        auto &g=w.game;
        assert(g.round==i);
        if(i==4){tap(A::GameHint);tap(card(g.hint));tap(A::GameReset);assert(g.bear==g.lake().origin&&g.steps==0);}
        for(int origin=0;origin<25;origin++){
            if((g.lake().trees>>origin)&1u)continue;
            Arcade proof=g;proof.bear=origin;
            for(int j=0;proof.bear!=proof.lake().cabin;++j){
                assert(j<25);int dir=proof.route();assert(dir>=0);
                proof.bear=proof.glide(proof.bear,dir);
            }
        }
        for(int j=0;j<g.lake().par;j++){
            tap(A::GameHint);assert(g.hint>=0&&g.hint<4);
            if(i==4&&j==0)show("Trail-hint");
            if(i==5&&j==2)show("Skating");
            tap(card(g.hint));w.advance(w.now+260);
        }
        assert(g.bear==g.lake().cabin&&g.steps==g.lake().par);
        w.advance(w.now+750);assert(g.stage==Stage::End);
        if(i<Arcade::levels)tap(A::GameNext);
    }
    show("Trail-score");tap(A::Back);tap(A::Back);
    std::puts("PASS fishing catches and mitten, stack misses and all 20 shelves, 12 ice trails from every ice tile, shortest hints and reset.");
    assert(w.page==P::Home);w.request=Request::None;
    tap(A::Settings);tap(A::Gift);show("Gift");tap(A::Record);show("Record");tap(A::ConfirmRecord);
    assert(w.request==Request::Record);w.hw.note=Note::Recording;w.hw.recorded=89134;w.hw.peak=8700;show("Recording");
    tap(A::StopRecording);assert(w.request==Request::Finish);
    w.hw.note=Note::Review;w.advance(w.now+250);assert(w.page==P::Review);show("Review");
    tap(A::Keep);assert(w.request==Request::Keep);
    w.hw.hasNote=true;w.hw.note=Note::Idle;w.advance(w.now+1000);show("Recorded");tap(A::Wrap);
    assert(w.wrapped&&w.page==P::Unwrap);show("Christmas");tap(A::Play);assert(!w.wrapped&&w.request==Request::Unpack);
    tap(A::Delete);show("Erase");tap(A::Back);tap(A::Back);
    tap(A::Settings);show("Settings");tap(A::Network);show("Network");
    tap(A::Campus);assert(!w.rememberCampus);show("Stanford-demo");
    // Locally administered sample used in tests only.
    std::strcpy(w.hw.station,"02:00:00:00:00:01");show("Stanford");
    tap(A::CampusRemember);assert(w.rememberCampus);tap(A::Back);
    tap(A::Campus);assert(!w.rememberCampus);tap(A::CampusConnect);
    assert(w.request==Request::CampusJoin && w.page==P::Network && !w.password[0]);
    w.request=Request::None;
    tap(A::EnterSSID);show("Keyboard");keys("local");tap(A::Next);tap(A::EnterPass);keys("password");show("Keyboard-secret");tap(A::Next);assert(!w.entry[0]);
    tap(A::Connect);show("Join");assert(!w.remember);tap(A::Connect);assert(w.request==Request::Join);
    w.hw.online=true;w.hw.net=Link::Online;tap(A::City);keys("seattle");tap(A::Next);assert(w.request==Request::Place);
    w.hw.net=Link::Place;std::strcpy(w.hw.weather.candidate,"Seattle, Washington, US");
    w.advance(w.now+200);show("Select-city");tap(A::SelectCity);assert(w.request==Request::Accept);
    w.hw.net=Link::Online;w.hw.epoch=1798217220;
    auto &wx=w.hw.weather;wx.ready=wx.havePlace=true;wx.offsetSeconds=-28800;wx.sampled=w.hw.epoch-60;
    wx.temp=3;wx.hi=6;wx.lo=-3;wx.code=1;
    std::strcpy(wx.place,"Seattle, US");
    for(int i=0;i<4;i++){wx.hours[i]=10+3*i;wx.codes[i]=i==0?2:i==1?1:i==2?45:80;wx.upcoming[i]=6-2*i;}
    show("Weather");tap(A::Units);assert(w.celsius);tap(A::Units);tap(A::Back);
    show("Clock");w.phrase.used=0;tap(A::Willow);assert(w.phrase.used==4);w.phrase.used=0;
    w.hw.mic=Mic::Listening;w.voice=true;show("Listening");tap(A::Willow);assert(w.request==Request::VoiceOnce);
    w.voice=false;w.hw.mic=Mic::Off;w.request=Request::None;tap(A::Voice);show("Voice-off");tap(A::Enable);assert(w.voice);
    w.hw.mic=Mic::Waiting;w.advance(w.now+3000);show("Voice-on");tap(A::Help);show("Commands");tap(A::Back);tap(A::Back);
    if(w.page==Page::Settings)tap(A::Back);
    assert(w.page==Page::Home);show("Willow");show("Telly");w.phrase.used=0;w.command(Command::Morning);assert(w.phrase.used==5);
    w.command(Command::Night);show("Night");tap(A::Rain);assert(w.rainEnd);
    w.advance(w.now+901000);assert(!w.rainEnd);tap(A::Close);
    w.hw.epoch+=7201;assert(!w.weatherFresh());tap(A::Weather);show("Stale");
    tap(A::Network);tap(A::Forget);tap(A::ConfirmForget);assert(!*w.ssid&&!*w.password&&!*w.city&&!w.remember);
    {
        World previous=w;
        w=World{};w.hw.touch=w.hw.codec=true;w.advance(0);
        tap(A::Games);tap(A::Radio);show("Radio-offline");tap(A::AirPlay);assert(w.page==P::Network);
        w.hw.online=true;w.hw.epoch=1798217220;
        w.change(P::Settings);tap(A::Radio);show("Radio");
        tap(A::AirPlay);assert(w.radio.wanted&&!w.radio.nap);auto run=w.radio.session;
        tap(A::NextStation);assert(w.radio.session!=run&&w.radio.selected==1);
        tap(A::AirNap);w.radio.status=Air::Playing;w.radio.level=62;show("Radio-playing");
        tap(A::Back);tap(A::Back);show("Home-radio");tap(A::Radio);assert(w.page==P::Radio);
        tap(A::AirNap);assert(w.radio.nap==30);w.advance(w.now+1800001);assert(!w.radio.wanted);
        tap(A::NextStation);tap(A::AirPlay);assert(w.radio.wanted&&w.radio.selected==2);
        w.startTimer(1);w.advance(w.now+1001);assert(w.page==P::Finished&&!w.radio.wanted);
        tap(A::Done);tap(A::Games);tap(A::Radio);tap(A::AirPlay);
        w.hw.online=false;w.advance(w.now+100);assert(!w.radio.wanted);
        w=World{};w.hw.online=w.hw.codec=true;w.hw.epoch=1798217220;
        w.advance(0);show("Home-air");assert(w.hit(240,277)==A::Radio);
        tap(A::Radio);tap(A::AirPlay);w.radio.status=Air::Playing;assert(!w.voice);
        tap(A::Listen);assert(w.page==P::Voice&&w.radio.wanted&&!w.voice);
        tap(A::Enable);tap(A::Back);w.hw.mic=Mic::Waiting;assert(w.page==P::Radio&&w.radio.wanted);
        show("Radio-voice");tap(A::Listen);assert(w.request==Request::VoiceOnce&&w.radio.wanted);
        w.request=Request::None;w.command(Command::RadioSleep);
        auto until=w.radio.sleepAt;
        assert(until==w.now+900000&&w.radio.fade(w.now)==256&&w.radio.fade(until-10000)==128&&w.radio.fade(until)==0);
        w.command(Command::PrevStation);assert(w.radio.selected==stationCount-1&&w.radio.sleepAt==until);
        w.command(Command::NextStation);assert(w.radio.selected==0);
        w.radio.level=56;w.radio.status=Air::Playing;
        tap(A::Back);assert(w.page==P::Home);w.advance(w.now+3000);show("Home-air-voice");
        assert(w.hit(368,190)==A::AirStop);
        w.command(Command::Quieter);assert(w.volume==4&&w.phrase.used==0);
        tap(A::AirStop);tap(A::Radio);
        assert(!w.radio.wanted);w.act(A::AirStop);assert(!w.radio.wanted);
        w.command(Command::PlayRadio);assert(w.radio.wanted);
        w.startTimer(240);auto end=w.deadline;
        assert(w.radio.wanted&&end>w.now);w.command(Command::StopRadio);
        assert(!w.radio.wanted&&w.deadline==end&&w.page==P::Timer);
        w.command(Command::StopRadio);assert(w.deadline==end);
        assert(duringRadio(Command::StopRadio)&&duringRadio(Command::Stop)&&duringRadio(Command::MuteMic));
        assert(!duringRadio(Command::Cancel)&&!duringRadio(Command::Message)&&!duringRadio(timerCommand(181)));
        std::puts("PASS radio voice opt-in, station wrap, hands-free sleep, quick stop, isolated timer.");
        std::puts("PASS radio presets, home shortcut, sleep countdown, offline, loss of Wi-Fi and timer priority.");
        w=previous;
    }
    {
        auto old=w;
        w=World{};w.hw.online=w.hw.codec=w.hw.touch=true;w.hw.epoch=1798217220;
        w.advance(0);tap(A::Radio);auto &r=w.radio;
        const auto gesture=[](int x,int y,int to,int end){
            show();w.touch(true,x,y);
            w.touch(true,(x+to)/2,(y+end)/2);w.advance(w.now+57);
            w.touch(true,to,end);w.touch(false,to,end);w.advance(w.now+228);
        };
        const auto left=[&](){gesture(420,100,105,110);};
        const auto right=[&](){gesture(80,120,385,109);};
        tap(A::Genres);assert(r.view==Guide::Genres);tap(A::Back);assert(r.view==Guide::Dial);
        // Replay portrait reports with short lift gaps and nearby contact
        // echoes through the actual debounce filter, in both orientations.
        for(bool flipped:{false,true}){
            board::TouchFilter filter;int time=0;bool previous=false;
            auto sample=[&](int x,int y,bool active){
                int col=flipped?319-y:y,row=flipped?x:479-x;
                auto p=filter.update(time,{int16_t(col),int16_t(row),active});time+=8;
                if(p.down||previous){
                    auto pos=board::landscape(p.x,p.y,flipped);
                    w.touch(p.down,pos.x,pos.y);
                }
                previous=p.down;w.advance(w.now+8);
            };
            show();
            for(int i=0;i<20;i++)sample(420-14*i,97+i/3,i!=4&&i!=5);
            for(int i=0;i<10;i++)sample(0,0,false);
            for(int i=0;i<5;i++)sample(157,105,true);
            for(int i=0;i<20;i++)sample(0,0,false);
            assert(r.selected==1&&!r.favorites&&!w.voice&&!r.wanted);
            right();assert(!r.selected);
        }
        std::puts("PASS one change per filtered swipe, both panel orientations, contact gap, lift and duplicate tap suppression.");
        tap(A::Favorites);show("Radio-empty");assert(r.view==Guide::Favorites&&!r.count());
        tap(A::Back);
        gesture(421,102,384,97);gesture(421,96,360,235);
        gesture(418,272,90,275);
        assert(!r.wanted&&r.favorites==0&&!r.selected);
        show();w.touch(true,420,100);w.touch(true,203,97);w.cancelTouch();w.touch(false,155,100);
        assert(!r.selected&&!r.favorites);
        std::set<std::string> names,urls;
        for(int i=0;i<stationCount;i++){
            assert(r.selected==i&&!r.wanted&&!r.favorites);
            assert(names.insert(r.station().name).second&&urls.insert(r.station().url).second);
            assert(!std::strncmp(r.station().url,"https://",8));
            char tmp[96];
            assert(r.station().address(false,tmp)==r.station().url);
            std::string next=r.station().address(true,tmp),primary=r.station().url;
            if(primary.find("https://ice5.somafm.com/")==0)primary[11]='6';
            assert(next==primary);
            left();
        }
        assert(!r.selected);
        right();assert(r.selected==stationCount-1);
        tap(A::Star);assert(r.saved(stationCount-1));
        left();left();left();left();assert(r.selected==3);tap(A::Star);w.advance(w.now+200);show("Radio-campus");
        tap(A::AllStations);assert(r.view==Guide::All);
        show("Radio-stations");
        tap(A::Genres);show("Radio-genres");assert(r.view==Guide::Genres);
        tap(A(int(A::Genre)+13));assert(r.sheet==13);
        tap(A(int(A::Save)+2));assert(r.saved(54)&&r.selected==3&&!r.wanted);
        w.advance(w.now+220);show("Radio-study");
        tap(A(int(A::Pick)+2));assert(r.selected==54&&r.view==Guide::Dial&&!r.onlyFavorites);
        w.advance(w.now+200);show("Radio-music");
        tap(A::AirPlay);tap(A::AirNap);
        const auto deadline=r.sleepAt;auto session=r.session;
        tap(A::AllStations);
        for(int i=0;i<genreCount;i++){
            left();assert(r.sheet==(14+i)%genreCount&&r.session==session);
            for(int k=0;k<perPage;k++)assert(r.row(k)==r.sheet*perPage+k);
        }
        assert(r.sheet==13);right();assert(r.sheet==12);
        tap(A::Favorites);assert(r.row(0)==3&&r.row(1)==54&&r.row(2)==59&&r.row(3)<0);
        r.status=Air::Playing;r.level=54;show("Radio-favorites");
        tap(A::Pick);assert(r.view==Guide::Dial&&r.selected==3&&r.onlyFavorites);
        left();assert(r.selected==54&&r.wanted&&r.session==session+2&&r.sleepAt==deadline);
        w.advance(w.now+230);r.status=Air::Playing;show("Radio-saved");
        w.command(Command::NextStation);assert(r.selected==59);
        w.command(Command::NextStation);assert(r.selected==3);
        right();assert(r.selected==59&&r.sleepAt==deadline);
        session=r.session;
        tap(A::Star);assert(!r.onlyFavorites&&!r.saved(59)&&r.wanted&&session==r.session);
        tap(A::Favorites);tap(A::Save);assert(r.count()==1&&r.row(0)==54);
        tap(A::Pick);session=r.session;left();assert(r.onlyFavorites&&r.selected==54&&r.session==session);
        tap(A::Favorites);tap(A::Save);
        assert(!r.favorites&&!r.onlyFavorites&&r.view==Guide::Favorites&&r.sheet==0);
        tap(A::Back);left();assert(r.selected==55&&r.sleepAt==deadline);
        tap(A::AllStations);tap(A::AirStop);assert(!r.wanted&&!r.sleepAt);
        for(int i=0;i<genreCount;i++){
            for(int j=0;j<perPage;j++)tap(A(int(A::Save)+j));
            left();
        }
        assert(r.count()==stationCount);tap(A::Favorites);
        for(int i=0;i<stationCount;i++){
            assert(r.pages()>0&&r.sheet<r.pages());
            tap(A::Save);
        }
        assert(!r.count()&&!r.pages()&&!r.sheet);
        tap(A::Back);r.session=Tuner::maxSession-1;
        std::set<unsigned> tags;
        for(int i=0;i<=stationCount;i++){
            r.start();const auto tag=r.tag();
            assert(tag&&tags.insert(tag).second&&int(tag&stationMask)==r.selected);
            assert(((tag<<3)|unsigned(Air::Failed))>>3==tag);
            if(i==1)assert(r.session==1);
            left();
            if(i==0)r.session=Tuner::maxSession;
        }
        r.stop();assert(!r.tag());
        std::puts("PASS all 60 stations and URLs, both swipes, canceled drags, 15 guide pages, high-bit stars, filtered voice and touch wrap, sleep across retunes, 32-bit tag rollover.");
        w=old;
    }
    {
        World saved=w; w=World{};w.hw.codec=true;w.voice=true;w.hw.mic=Mic::Waiting;
        w.command(timerCommand(62));w.command(Command::Rain);w.advance(510);
        assert(w.rainEnd>0&&w.active());
        w.command(Command::Cancel);assert(!w.active()&&w.rainEnd>0&&w.page==P::Night);
        w.command(timerCommand(62));w.command(Command::Rain);
        w.command(Command::StopRain);assert(!w.rainEnd&&w.active());
        w.command(Command::Breathe);assert(w.page==P::Breathe);
        w.command(Command::Stop);assert(w.page==P::Night&&w.active());
        w.command(Command::Breathe);w.command(Command::StopBreathing);
        assert(w.page==P::Night&&w.active());
        w.command(Command::Stop);assert(!w.active());
        w.command(Command::AskDuration);assert(w.promptAt>=0);w.command(Command::Stop);
        assert(w.promptAt<0&&w.page==P::Home);
        w.request=Request::None;w.dropAnswer=false;w.phrase={};
        w.command(Command::AskDuration);w.hw.playing=true;w.advance(w.now+180);
        w.hw.playing=false;w.advance(w.now+910);assert(w.request==Request::VoiceOnce);
        w.act(A::Back);assert(w.page==P::Home&&w.dropAnswer&&w.request==Request::None);
        w.phrase={};w.command(Command::AskDuration);w.command(Command::Cancel);
        assert(w.page==P::Home&&w.promptAt<0&&!w.active());
        w.command(timerCommand(10));w.advance(w.now+10100);assert(w.page==P::Finished);
        w.command(Command::Cancel);assert(w.request==Request::Stop&&w.page==P::Home);
        std::puts("PASS targeted and general stops, timer prompt cancellation, late answers discarded, alarm dismissal.");
        w=saved;
    }
    std::set<int> codes{' '};
    for(int mode=0;mode<3;mode++)for(int i=0;i<4;i++){
        const auto *row=keyRow(mode==2,mode==1,i);
        assert(std::strlen(row)==10);for(int n=0;n<10;n++)codes.insert(int(row[n]));
    }
    for(int i=32;i<=126;i++)assert(codes.count(i));
    w=World{};
    w.hw.touch=w.hw.codec=true;w.voice=true;w.hw.mic=Mic::Waiting;
    w.command(Command::Again);
    assert(w.promptAt>=0&&w.phrase.ids[0]==words::howLong&&!w.active());
    w.advance(100);assert(w.request==Request::None);
    w.hw.playing=true;w.hw.speech=90;w.advance(320);show("Timer-asking");
    assert(w.request==Request::None);
    w.hw.playing=false;w.hw.speech=-1;w.advance(1020);assert(w.request==Request::VoiceOnce);
    w.request=Request::None;w.hw.mic=Mic::Listening;w.advance(1260);show("Timer-listening");
    w.hw.mic=Mic::Waiting;w.phrase={};w.command(timerCommand(4501));show("Timer-hours");
    assert(w.phrase.used==4&&w.phrase.ids[0]==words::hours1&&w.phrase.ids[1]==words::minutes15&&w.phrase.ids[2]==words::seconds1);
    w.hw.playing=true;w.hw.speech=75;w.advance(1580);show("Timer-readback");
    w.hw.playing=false;w.hw.speech=-1;
    w.command(Command::Pause);auto remaining=w.remaining();assert(remaining>4500000);
    w.command(timerCommand(90));w.advance(4000);assert(w.remaining()==remaining);
    w.command(Command::Resume);w.command(timerCommand(15));assert(w.remaining()==remaining);
    w.command(Command::Cancel);assert(!w.active());
    w.command(Command::Again);assert(w.active()&&w.duration==4501);
    w.advance(w.now+4501000);assert(w.page==P::Finished);
    w.command(Command::Finish);assert(!w.active());
    w.command(timerCommand(86401));assert(!w.active());
    w.command(Command::AskDuration);w.hw.playing=true;w.advance(w.now+150);
    w.change(P::Home);w.hw.playing=false;w.advance(w.now+900);assert(w.request==Request::None);
    w.command(Command::AskDuration);w.hw.playing=true;w.advance(w.now+150);
    w.voice=false;w.hw.playing=false;w.advance(w.now+900);assert(w.request==Request::None&&w.promptAt<0);
    w.voice=true;w.phrase={};w.now+=5000;show("Timer-custom");tap(A::Listen);
    assert(w.request==Request::VoiceOnce);w.request=Request::None;
    tap(A::EditTimer);tap(A::ClearTimer);tap(A::ExactStart);
    assert(w.timerEditor&&!w.active());
    tap(A::TimerHours);auto digit=[](int n){tap(A(int(A::Digit)+n));};
    digit(2);digit(4);digit(0);digit(0);digit(0);digit(1);
    tap(A::ExactStart);assert(w.timerEditor&&!w.active());
    tap(A::ClearTimer);tap(A::TimerHours);digit(0);digit(1);digit(1);digit(2);digit(0);digit(9);show("Timer-keypad");
    tap(A::ExactStart);assert(w.duration==4329&&w.active()&&!w.timerEditor);tap(A::Cancel);
    tap(A::EditTimer);tap(A::Back);assert(!w.active()&&!w.timerEditor);
    for(int i=1;i<=86400;i++){
        w.phrase={};w.command(timerCommand(i));assert(w.duration==i&&w.active()&&w.remaining()==1000LL*i);
        w.phrase={};w.command(Command::Remaining);
        assert(w.phrase.used==int(i>=3600)+int((i/60)%60!=0)+int(i%60!=0));
        w.command(Command::Cancel);assert(!w.active()&&w.phrase.used<=18);
    }
    w.command(timerCommand(86400));show("Timer-day");w.command(Command::Cancel);
    w=World{};
    w.hw.epoch=0;w.manualAt=-1;w.change(P::Home);
    w.now=0xffffffffu-100;w.startTimer(60);w.advance(w.now+60001);assert(w.page==P::Finished);
    {
        World old=w;w=World{};
        w.hw.touch=w.hw.online=w.hw.codec=true;
        w.hw.epoch=1798217220;w.zone=-480;w.autoZone=false;
        w.voice=true;w.hw.mic=Mic::Waiting;
        w.advance(500);tap(A::Radio);
        auto &r=w.radio;
        r.tune(54,false,w.now,1);
        tap(A::Star);tap(A::AirPlay);r.status=Air::Playing;r.level=65;
        port::Track demo{"Moonlit Postcards","Juniper & the Pines"};
        const auto source=r.tag();
        assert(r.updateTrack(source,demo,w.now,true)&&r.onAir()&&r.feedExpiry);
        w.advance(w.now+222);
        show("Now-playing");
        assert(w.now-r.trackSince==222);
        assert(w.hit(253,113)==A::NowPlaying);
        tap(A::NowPlaying);assert(r.view==Guide::Song);show("Now-big");
        tap(A::Back);assert(r.view==Guide::Dial);
        const auto unchanged=r.trackSince;
        assert(!r.updateTrack(source,demo,w.now,true));
        assert(r.trackSince==unchanged);
        tap(A::Back);w.advance(w.now+1300);show("Now-home");
        assert(w.hit(317,126)==A::NowPlaying&&w.hit(320,185)==A::AirStop);
        tap(A::NowPlaying);assert(w.page==P::Radio&&r.view==Guide::Song);
        tap(A::Back);tap(A::Back);assert(w.page==P::Home);
        w.startTimer(70);w.change(P::Home);show();
        assert(w.hit(317,126)==A::Timer);
        w.deadline=0;w.phrase={};tap(A::Radio);
        assert(r.updateTrack(source,{"Lanterns Along the Midnight Railway","Last Ferry & the Northern Lights"},w.now));
        const auto start=r.trackSince;
        assert(!r.updateTrack(source,demo,w.now,true)&&!r.feedExpiry);
        show("Now-long");tap(A::NowPlaying);show("Now-wrap");tap(A::NowPlaying);
        w.advance(start+5600);show("Now-scroll");
        w.advance(start+11400);show("Now-end");
        assert(r.updateTrack(source,{"Caf\xe9 de No\xebl","Andr\xe9 Mu\xf1oz"},w.now));
        show("Now-accent");
        assert(r.updateTrack(source,{"The Late Show",""},w.now));show("Now-show");
        assert(!r.updateTrack(source,{},w.now,true)&&r.onAir());
        assert(r.updateTrack(source,demo,w.now,true)&&r.feedExpiry);
        assert(r.updateTrack(source,{"The Late Show",""},w.now));
        tap(A::NowPlaying);assert(r.view==Guide::Song);
        assert(r.updateTrack(source,demo,w.now)&&r.view==Guide::Song);
        assert(r.updateTrack(source,{},w.now)&&!r.onAir()&&r.view==Guide::Dial);
        assert(r.updateTrack(source,demo,w.now,true));
        w.advance(w.now+90001);assert(!r.track.present()&&!r.onAir());
        assert(r.updateTrack(source,demo,w.now));
        tap(A::NowPlaying);tap(A::NextStation);
        assert(r.wanted&&!r.track.present()&&!r.onAir()&&r.view==Guide::Dial);
        assert(!r.updateTrack(source,demo,w.now));
        r.status=Air::Playing;assert(!r.updateTrack(source,demo,w.now,true));
        tap(A::PrevStation);r.status=Air::Playing;
        assert(!r.updateTrack(source,demo,w.now)&&!r.onAir());
        assert(r.updateTrack(r.tag(),demo,w.now));
        w.command(Command::StopRadio);
        assert(!r.wanted&&!r.feedExpiry&&!r.track.present());
        assert(!r.updateTrack(source,demo,w.now,true)&&!r.track.present());
        std::puts("PASS current song and artist, timer priority, long labels, takeover, stale replies, expiry, retuning and stop.");
        w=old;
    }
    {
        World old=w;w=World{};
        w.hw.touch=w.hw.store=w.hw.codec=true;
        w.giftQueued=true;w.welcome();
        w.advance(0);show("Gift-first");
        w.advance(650);show("Gift-waiting");
        w.advance(1550);show("Gift-open");
        w.advance(2350);show("Gift-telly");
        assert(w.phrase.used==1&&w.phrase.holiday&&w.phrase.ids[0]==words::welcome);
        w.phrase={};
        w.advance(4150);show("Gift-wave");assert(!w.phrase.used&&w.blocked());
        w.advance(6140);assert(w.tour==1&&w.giftQueued&&!w.giftChanged);
        show("Tour-bear");tap(A::Willow);assert(w.page==P::Welcome&&w.tour==1);
        tap(A::TourBack);assert(w.tour==0);w.advance(w.now+6200);
        tap(A::TourNext);show("Tour-timer");
        tap(A::TourNext);show("Tour-radio");
        tap(A::TourNext);show("Tour-local");
        tap(A::Skip);assert(!w.giftQueued&&w.giftChanged&&w.page==P::Home);w.giftChanged=false;
        w.change(P::Settings);show("Gift-settings");tap(A::GiftMode);
        assert(w.giftQueued&&w.giftChanged&&w.page==P::Settings);show("Gift-armed");
        w.giftChanged=false;w.welcome(4);tap(A::Clock);assert(w.page==P::SetTime&&!w.giftQueued);
        w.welcome(4);tap(A::Network);assert(w.page==P::Network&&!w.giftQueued);
        w.welcome(1);tap(A::Skip);assert(w.page==P::Home);
        w.hw.epoch=1772963999;assert(w.localEpoch()==1772963999-28800);
        w.hw.epoch++;assert(w.localEpoch()==1772964000-25200);
        w.hw.epoch=1793523600;assert(w.localEpoch()==1793523600-28800);
        std::puts("PASS Christmas tap, replay, greeting, four tutorial cards, skip, setup destinations and automatic Pacific time.");
        w=old;
    }
    for(int i=0;i<=int(P::Radio);i++){w.change(P(i));show();}
    std::mt19937 rng(72981);
    for(int i=0;i<700;i++){
        if(i%8==0)w.change(P(rng()%(int(P::Radio)+1)));
        else if(i%5==0)w.command(Command(rng()%161));
        show();
        int x=int(rng()%480),y=int(rng()%320);
        w.touch(true,x,y);w.touch(true,x+(rng()%20),y+(rng()%15));w.touch(false,x,y);
        w.advance(w.now+int(rng()%60000));w.phrase.used=0;
        assert(w.entrySize>=0&&w.entrySize<=63&&w.volume>=0&&w.volume<=10);
    }
    for(int board=0;board<int(Arcade::all);++board){
        int state=board,steps=0;
        while(state!=Arcade::all){
            int k=Arcade::suggest(state);
            assert(k>=0 && k<9 && ++steps<=9);state^=Arcade::neighborhood(k);
        }
    }
    w=World{};w.startTimer(5);w.act(A::Games);w.act(A::Flight);w.act(A::GameStart);
    for(int i=0;i<50;i++)w.advance(w.now+100);
    assert(w.page==P::Finished && w.returnGame && w.game.stage==Stage::Pause);
    tap(A::Done);assert(w.page==P::PlayGame);tap(A::GameResume);
    assert(w.game.stage==Stage::Play);
    std::puts("PASS flight steering and pause, timer interruption and resume, all six pairs, all 511 non-winning boards and all eight cabins");
    // A timer expiring mid-recording may not appear on the microphone.
    w=World{};w.startTimer(1);w.phrase.used=0;w.change(P::Record);w.hw.note=Note::Recording;
    w.advance(1001);assert(w.alarmPending&&w.page==P::Record&&w.phrase.used==0);
    w.hw.note=Note::Review;w.advance(1200);assert(w.page==P::Review);
    w.act(A::Discard);w.advance(1250);assert(w.page==P::Finished&&!w.alarmPending&&w.phrase.ids[0]==words::done);
    // Setup exit, backtracking after a city result and manual time zone changes.
    w=World{};w.hw.online=true;w.hw.net=Link::Place;w.change(P::CityChoice);
    w.act(A::Another);w.act(A::Back);w.advance(370);assert(w.page==P::Network);
    std::strcpy(w.password,"example-only");w.change(P::Home);assert(!*w.password);
    w.hw.epoch=1800000000;w.hw.weather.havePlace=true;w.hw.weather.offsetSeconds=3600;
    w.act(A::ZoneMinus);assert(w.zone==45);w.act(A::ResetZone);assert(w.localEpoch()==w.hw.epoch+3600);
    // Every shortcut here is a touch on the actual pixel bounds.
    w=World{};w.hw.codec=w.hw.store=w.hw.touch=true;show();
    assert(w.hit(437,181)==A::Nook&&w.hit(346,191)==A::Voice);
    tap(A::Nook);w.advance(w.now+2300);show("Fireside");assert(!w.active());
    tap(A::PageTurn);w.advance(w.now+240);show("Turning-page");
    tap(A::Cocoa);w.advance(w.now+2900);show("Cocoa");w.advance(w.now+7600);
    tap(A::Study);assert(w.session==Session::Study&&w.duration==1500&&w.phrase.ids[0]==words::study);
    w.phrase={};w.advance(w.now+109000);show("Study");tap(A::Pause);
    auto left=w.remaining();tap(A::Breathe);w.advance(w.now+3570);show("Breathe-in");
    w.advance(w.now+2010);show("Breathe-out");
    w.advance(w.now+60000);assert(w.breathMillis()==60000&&w.remaining()==left);show("Breathe-done");
    tap(A::Back);tap(A::Pause);
    auto due=w.deadline;
    tap(A::Back);w.command(Command::Tea);assert(w.deadline==due&&w.duration==1500);
    w.phrase={};w.advance(w.deadline+2);show("Study-done");
    assert(w.chapters==1&&w.page==P::Finished&&w.phrase.rings()&&w.phrase.ids[0]==words::studyDone);
    w.phrase={};tap(A::Tea);assert(w.duration==300&&w.session==Session::Tea);
    w.phrase={};w.advance(w.deadline);assert(w.page==P::Finished&&w.phrase.ids[0]==words::backToIt);
    assert(w.chapters==1);tap(A::Done);assert(w.page==P::Home);
    tap(A::Night);tap(A::Rain);auto stop=w.rainEnd;
    tap(A::Breathe);assert(w.bedside()&&w.rainEnd==stop);
    tap(A::Back);assert(w.page==P::Night&&w.rainEnd==stop);
    tap(A::Close);assert(!w.bedside()&&!w.rainEnd);
    w=World{};w.hw.codec=w.hw.touch=w.hw.store=true;
    tap(A::Voice);tap(A::Enable);w.hw.mic=Mic::Waiting;
    tap(A::Teach);show("Teach");tap(A::Take);w.hw.signal=75;w.advance(w.now+840);show("Take-one");
    w.finishLesson(Answer::Good);show("Take-two");tap(A::Take);w.finishLesson(Answer::Good);show("Save-pattern");
    tap(A::KeepWake);w.finishLesson(Answer::Good);show("Wake-saved");
    tap(A::ForgetWake);show("Erase-phrase");tap(A::CancelWake);tap(A::Back);tap(A::Disable);tap(A::Back);
    assert(w.page==P::Home);tap(A::Settings);assert(w.page==P::Settings);
    tap(A::VoiceTest);w.hw.playing=true;w.hw.speech=90;show("Biscuit");
    tap(A::SoundUp);assert(w.volume==6);tap(A::Stop);assert(w.request==Request::Stop);
    w.request=Request::None;w.hw.playing=false;w.hw.speech=-1;w.phrase={};
    w.change(P::Home);w.startTimer(10);w.hw.playing=true;w.hw.speech=74;
    show("Talking-timer");
    w.change(P::Weather);show("Talking-weather");
    w.change(P::Night);show("Talking-night");
    w.change(P::Nook);show("Talking-study");
    w.change(P::Games);show("Talking-games");
    std::puts("PASS Fireside taps, focus and break handoff, timer collision, six rounds, night rain, animated speech and wake setup");
    // A split touch on the gear is a single tap. A deliberate return after a real lift still works.
    w=World{};show();
    board::TouchFilter filter;int edges=0;bool previous=false;
    auto sample=[&](uint32_t t,bool down){
        auto p=filter.update(t,{22,452,down});
        if(previous!=p.down){auto q=board::landscape(p.x,p.y,false);w.touch(p.down,q.x,q.y);edges++;show();}
        previous=p.down;
    };
    for(unsigned i=0;i<512;i+=8)sample(i,i<40||(i>=128&&i<240));
    assert(edges==2&&w.page==P::Settings);
    for(unsigned i=512;i<800;i+=8)sample(i,i<580);
    assert(edges==4&&w.page==P::Home);
    std::puts("PASS duplicate touch rejection, timer while recording, city change, local greetings and voice shortcut");
    std::puts("PASS 27 pages and variants, gift record/review/wrap, offline clock, setup, all 95 printable keys, forecast age, 86,400 timer durations, two-step listening, pause/expiry, uptime rollover, 700 random gestures.");
}
