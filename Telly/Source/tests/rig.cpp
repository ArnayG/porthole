#include "s3_io.hpp"
#include "nvs.h"

// Only in disposable QEMU flash. Reuse actual IDF NVS and the normal
// startup + sound loop, with synthetic codec input from s3_io.hpp.
static uint8_t phaseNumber(){
    nvs_handle_t h;uint8_t n=0;
    if(nvs_open("rig_state",NVS_READONLY,&h)==ESP_OK){
        CHECK(nvs_get_u8(h,"boot",&n)==ESP_OK);
        nvs_close(h);
    }
    return n;
}
static void nextBoot(uint8_t next){
    nvs_handle_t h;
    CHECK(nvs_open("rig_state",NVS_READWRITE,&h)==ESP_OK);
    CHECK(nvs_set_u8(h,"boot",next)==ESP_OK && nvs_commit(h)==ESP_OK);
    nvs_close(h);
}
static void savedChoice(bool on){
    nvs_handle_t h;uint8_t value=0;
    CHECK(nvs_open("willow",NVS_READONLY,&h)==ESP_OK);
    auto rc=nvs_get_u8(h,"voice_auto",&value);
    CHECK(on?(rc==ESP_OK && value==0xa5):rc==ESP_ERR_NVS_NOT_FOUND);
    nvs_close(h);
}

void observe(port::World &w){
    using A=port::Action;using P=port::Page;
    static int step=0;
    static int64_t at=0;
    static unsigned last=0;
    if(step==99||w.now<at)return;
    // Serialized QEMU can deliver 10 ms blocks slower than wall time
    // during a concurrent IDF build. Wait for the same completion as the
    // UI, including the last RX stop. Never extend the real 5.6 s timeout.
    if(step>=82&&step<=84&&(port::recording(w.lesson)||inputOn)){
        CHECK(w.now-w.lessonSince<5600);
        return;
    }
    CHECK(w.hw.touch && w.hw.codec && w.hw.store);
    static const auto cycle=phaseNumber();
    static bool sawWelcome=false;
    if(w.page==P::Welcome){
        CHECK(!inputOn&&!countIn&&w.giftQueued);
        sawWelcome=true;
        if(!w.tour){CHECK(w.tourAge()<6900);return;}
        if(w.tour==1){
            CHECK(audible>1800&&!w.hw.playing);
            printf("RIG Christmas greeting and tutorial, input off, replay=%d.\n",int(w.hw.savedWifi));
        }
        if(w.tour<4){w.act(A::TourNext);at=w.now+335;return;}
        CHECK(!w.hw.hasNote);
        w.act(A::Skip);CHECK(w.page==P::Home&&!w.giftQueued&&w.giftChanged);
        audible=0;at=w.now+510;return;
    }
    if(sawWelcome)CHECK(step>=30||!w.giftQueued);

    if(!step && cycle>=5)step=100;
    if(!step && w.hw.savedWifi)step=!std::strcmp(w.ssid,"Stanford")?60:40;
    if(step<26)CHECK(!w.hw.online);
    auto go=[&](int delay){at=w.now+delay;++step;};
    if(!step && w.hw.hasNote){
        CHECK(!sawWelcome);
        CHECK(!inputOn && !countIn && w.wrapped && w.page==P::Unwrap);
        CHECK(!board::voiceFailed());
        if(!board::voiceReady())return;
        CHECK(w.volume==4 && w.brightness==7 && w.sensitivity==2 && w.hw.learned && !w.voice);
        step=20;
    }
    switch(step){
    case 0:
        CHECK(sawWelcome && !w.giftQueued && !w.giftChanged);
        CHECK(!inputOn && !countIn && !w.voice && !w.hw.hasNote);
        CHECK(es[0x14]==0 && es[0x17]==0 && es[0x0d]==0x31);
        CHECK(!board::voiceFailed());
        if(!board::voiceReady())return;
        CHECK(duty==628);
        printf("RIG ready. Cold start, mic off, no Wi-Fi\n");fflush(stdout);
        // Drive the actual I2C filter through the on-screen star. Any
        // story can be selected. Neither the mic nor speaker should start.
        contact=w.pal.pinY*480+w.pal.pinX+1;go(195);step=70;break;
    case 70:
        CHECK(w.pal.holding() && !countIn);contact=0;go(335);break;
    case 71:
        CHECK(!w.pal.holding() && w.pal.scene>=port::Story::Drift && w.pal.scene<=port::Story::Pilot);
        CHECK(!audible && !countIn && !w.voice);last=frames;
        contact=210*480+169+1;go(190);break;
    case 72:
        CHECK(w.pal.holding());contact=96*480+169+1;go(165);break;
    case 73:
        contact=0;go(338);break;
    case 74:
        CHECK(w.pal.scene==port::Story::Toss && w.page==P::Home && !w.voice);
        CHECK(!audible && !countIn && frames>last);
        printf("RIG cub star and paw flick passed through the touch filter. Quiet audio, mic off.\n");
        w.act(A::Voice);w.act(A::Enable);w.act(A::Sense);w.act(A::Teach);
        CHECK(w.voice&&w.page==P::Teach && w.sensitivity==2);
        step=80;go(210);break;
    case 81:
        CHECK(!inputOn && !w.hw.learned && w.hw.learnAvailable);
        demoWake=0;w.act(A::Take);go(2700);break;
    case 82:
        CHECK(w.takes==1 && w.lesson==port::Lesson::None && !inputOn);
        demoWake=0;w.act(A::Take);go(2700);break;
    case 83:
        CHECK(w.takes==2 && w.lesson==port::Lesson::None && !inputOn);
        demoWake=0;w.act(A::TryWake);go(2700);break;
    case 84:
        CHECK(w.lesson==port::Lesson::None && !inputOn && !w.hw.learned && w.takes==2);
        CHECK(!std::strcmp(w.feedback,"Your phrase matched!"));
        demoWake=-1;w.act(A::KeepWake);go(490);break;
    case 85:
        // Serialized emulation can stretch a flash commit across frames.
        // Capture must remain disabled for the entire storage operation.
        if(w.lesson==port::Lesson::Save){CHECK(!inputOn && w.now-at<3000);return;}
        CHECK(w.lesson==port::Lesson::None&&w.hw.learned&&!inputOn);
        CHECK(countIn>120);
        w.act(A::Back);w.act(A::Disable);w.act(A::Back);w.act(A::Back);
        CHECK(w.page==P::Home && !w.voice);
        printf("RIG two opt-in synthetic takes, private practice and explicit save OK.\n");
        countIn=0;
        step=0;
        w.act(A::SoundDown);w.act(A::Dim);
        w.act(A::Timer);go(100);break;
    case 1:{
        CHECK(w.page==P::Timer && w.hit(424,211)==A::Try);
        contact=211*480+424+1;go(160);break;
    }
    case 2:contact=0;go(450);break;
    case 3:CHECK(w.active() && w.duration==5);go(5200);break;
    case 4:
        CHECK(w.page==P::Finished && audible>100 && ampOn && !countIn);
        printf("RIG timer OK\n");fflush(stdout);
        w.act(A::Done);
        w.command(port::timerCommand(3662));
        CHECK(w.active()&&w.duration==3662);
        w.command(port::Command::Rain);w.command(port::Command::StopRain);
        CHECK(!w.rainEnd&&w.active());
        w.command(port::Command::Breathe);w.command(port::Command::Stop);CHECK(w.active()&&w.page==P::Night);
        w.command(port::Command::Stop);CHECK(!w.active());
        w.phrase={};printf("RIG 1h 1m 2s, rain and breathing stop commands OK\n");
        w.act(A::Games);go(350);step=51;break;
    case 51:
        CHECK(w.page==P::Games);
        w.act(A::Lights);w.act(A::GameStart);go(250);break;
    case 52:
        CHECK(w.page==P::PlayGame && w.game.lit!=port::Arcade::all);
        w.act(A::GameHint);CHECK(w.game.hint>=0);
        w.act(A(int(A::Cell)+w.game.hint));CHECK(w.game.lit==port::Arcade::all);go(920);break;
    case 53:
        CHECK(w.game.stage==port::Stage::End);
        w.act(A::Back);w.act(A::Flight);w.act(A::GameStart);
        go(900);break;
    case 54:
        CHECK(w.game.kind==port::Game::Flight);
        w.act(A::Back);w.act(A::Pairs);w.act(A::GameStart);go(240);break;
    case 55:
        CHECK(w.page==P::PlayGame && w.game.kind==port::Game::Pairs);
        w.act(A::Cell);CHECK(w.game.first==0);
        w.act(A::Back);w.act(A::Fishing);w.act(A::GameStart);go(330);break;
    case 56:
        CHECK(w.game.kind==port::Game::Fishing&&w.game.fish>=0);
        w.act(A(int(A::Cell)+w.game.fish));CHECK(w.game.score==1);
        w.act(A::Back);w.act(A::Stack);w.act(A::GameStart);go(220);break;
    case 57:
        CHECK(w.game.kind==port::Game::Stack);w.act(A::Cell);CHECK(w.game.score==1);
        w.act(A::Back);w.act(A::Trail);w.act(A::GameStart);go(300);break;
    case 58:
        w.act(A::GameHint);CHECK(w.game.kind==port::Game::Trail&&w.game.hint>=0);
        w.act(A(int(A::Cell)+w.game.hint));CHECK(w.game.steps==1);
        printf("RIG played all six games\n");
        w.act(A::Back);w.act(A::Back);w.act(A::Settings);w.act(A::Gift);w.act(A::Record);
        go(100);step=5;break;
    case 5:CHECK(!countIn);w.act(A::ConfirmRecord);go(1600);break;
    case 6:
        CHECK(inputOn && w.hw.recorded>=8000 && w.hw.note==port::Note::Recording);
        w.act(A::StopRecording);go(220);break;
    case 7:
        CHECK(w.page==P::Review && !inputOn && es[0x14]==0);
        last=audible;w.act(A::Play);go(500);break;
    case 8:
        CHECK(audible>last);w.act(A::Keep);go(100);break;
    case 9:
        if(w.hw.note==port::Note::Saving || (w.page==P::Review && w.hw.note==port::Note::Idle))return;
        printf("RIG after keep page %d status %d saved %d samples %d\n",int(w.page),int(w.hw.note),int(w.hw.hasNote),w.hw.recorded);
        CHECK(w.hw.hasNote && w.page==P::Gift);
        w.act(A::Enable);CHECK(w.voice);step=110;go(190);break;
    case 111:
        savedChoice(true);
        w.act(A::Wrap);go(190);step=10;break;
    case 10:
        savedChoice(false);
        CHECK(w.page==P::Unwrap && w.wrapped && !w.voice && !inputOn && duty==480);
        printf("RIG PASS synthetic recording, playback, save and wrap. %u frames.\n",frames);
        fflush(stdout);step=99;break;
    case 20:
        w.act(A::Play);go(500);break;
    case 21:
        CHECK(w.page==P::Gift && !w.wrapped && w.hw.hasNote && audible>100 && !countIn);
        w.act(A::Delete);go(100);break;
    case 22:
        CHECK(w.page==P::Erase);w.act(A::Erase);go(240);break;
    case 23:
        if(w.hw.note==port::Note::Erasing)return;
        CHECK(!w.hw.hasNote && !countIn && w.hw.note==port::Note::Idle);
        // Deletion can complete before the final speaker DMA buffers drain.
        // Teaching is intentionally blocked during this short tail.
        if(w.hw.playing){CHECK(w.now-at<2400);return;}
        w.act(A::Back);w.act(A::Voice);w.act(A::Enable);w.act(A::Teach);
        CHECK(w.voice&&w.page==P::Teach&&w.hw.learned&&!w.hw.playing);
        w.act(A::ForgetWake);CHECK(w.eraseQuestion&&w.hw.learned);
        w.act(A::ForgetWake);go(680);step=87;break;
    case 87:
        if(w.lesson==port::Lesson::Forget){CHECK(!inputOn && !countIn && w.now-at<3000);return;}
        CHECK(!w.hw.learned && w.lesson==port::Lesson::None && !inputOn && !countIn);
        printf("RIG wake profile survived restart, mic off, explicit erase OK.\n");
        w.act(A::Back);w.act(A::Disable);w.act(A::Back);w.act(A::Back);
        step=23;w.act(A::Night);w.act(A::Rain);last=audible;go(400);break;
    case 24:
        CHECK(duty==38 && audible>last && w.rainEnd>w.now && !countIn);
        w.act(A::Close);go(800);break;
    case 25:
        CHECK(w.page==P::Home && !w.rainEnd && duty==480 && !countIn);
        printf("RIG cold boot, settings, opening present, playback, erase, night and rain.\n");
        w.act(A::Settings);w.act(A::Network);
        std::strcpy(w.ssid,"Rig simulation");
        std::strcpy(w.password,"only-a-dummy");
        CHECK(!w.remember);
        w.act(A::Connect);w.act(A::Connect);go(800);break;
    case 26:
        if(w.hw.net==port::Link::Fetching){CHECK(w.now-at<2600);return;}
        CHECK(w.weatherFresh() && !std::strcmp(w.hw.weather.place,"Palo Alto, CA"));
        CHECK(w.hw.online && w.hw.net==port::Link::Online && !w.hw.savedWifi && !w.password[0]);
        CHECK(w.hw.epoch==1800000000 && !w.voice && !countIn);
        w.act(A::Radio);w.act(A::AirPlay);CHECK(w.radio.wanted);last=audible;
        go(500);step=90;break;
    case 90:
        CHECK(!inputOn&&w.radio.wanted);
        if(w.radio.status!=port::Air::Playing||audible<last+200){
            CHECK(w.now-at<22000);return;
        }
        CHECK(!w.hw.talking()&&w.hw.speech<0&&ampOn);
        CHECK(w.radio.onAir()&&!std::strcmp(w.radio.track.title,"Moonlit Postcards"));
        CHECK(!std::strcmp(w.radio.track.artist,"North Ferry")&&!w.radio.feedExpiry);
        printf("RIG ICY artist and title displayed during synthetic MP3 playback OK\n");
        w.act(A::NowPlaying);CHECK(w.radio.view==port::Guide::Song);
        w.act(A::AirNap);CHECK(w.radio.nap==15);w.act(A::AirPlay);
        CHECK(w.radio.view==port::Guide::Dial);
        go(380);break;
    case 91:
        CHECK(!w.radio.wanted&&!inputOn&&!w.radio.track.present());
        printf("RIG 44.1 kHz stereo MP3 speech to 16 kHz speaker, sleep, stop, mic closed OK\n");
        // Leave a low and a high favorite, then stream on the highest ID.
        w.act(A::Star);w.act(A::PrevStation);w.act(A::Star);
        CHECK(w.radio.selected==port::stationCount-1&&w.radio.count()==2);
        w.act(A::AirPlay);CHECK(w.radio.wanted);last=audible;go(680);break;
    case 92:
        if(!w.radio.onAir()||audible==last){CHECK(w.now-at<20000);return;}
        CHECK(!std::strcmp(w.radio.track.title,"Tundra Lights")&&w.radio.feedExpiry>w.now);
        CHECK(!std::strcmp(w.radio.track.artist,"North Ferry"));
        printf("RIG artist and title from separate simulated station feed OK\n");
        CHECK(!inputOn&&!countIn);mirrored=0;last=audible;
        w.act(A::Listen);CHECK(w.page==P::Voice&&!w.voice&&w.radio.wanted);
        w.act(A::Enable);w.act(A::Back);commandSample=0;
        w.act(A::NowPlaying);CHECK(w.radio.view==port::Guide::Song);
        go(450);break;
    case 93:
        CHECK(inputOn&&w.voice&&w.page==P::Radio&&!w.hw.talking());
        if(w.radio.wanted){CHECK(w.now-at<11500);return;}
        CHECK(!w.radio.track.present()&&w.radio.view==port::Guide::Dial);
        printf("RIG enlarged view closed on voice stop OK\n");
        CHECK(w.hw.mic!=port::Mic::Listening && countIn>115 && mirrored>1 && audible>last);
        w.act(A::Disable);commandSample=-1;go(520);break;
    case 94:
        CHECK(!w.radio.wanted&&!inputOn&&!w.voice&&es[0x17]==0);
        printf("RIG radio full-duplex opt-in, DMA reference, injected Hey Telly stop radio, mic muted OK\n");
        countIn=0;
        CHECK(w.radio.selected==port::stationCount-1&&w.radio.count()==2);
        w.change(P::Network);step=26;w.act(A::City);
        for(const char *c="Frost";*c;c++)w.addKey(*c);
        w.act(A::Next);go(720);break;
    case 27:
        CHECK(w.page==P::CityChoice && w.hw.weather.ready && w.hw.net==port::Link::Place);
        w.act(A::SelectCity);go(900);break;
    case 28:
        CHECK(w.page==P::Weather && w.weatherFresh() && w.hw.weather.temp==5 && !w.hw.savedWifi);
        CHECK(w.hw.weather.offsetSeconds==-28800);
        w.act(A::Network);go(1500);break;
    case 29:
        w.act(A::Connect);CHECK(w.page==P::ConfirmNetwork && !w.remember);
        w.act(A::SaveWifi);w.act(A::Connect);go(850);break;
    case 30:
        // Flash emulation can take longer than the first 850 ms poll.
        // Only allow the in-flight states more time, never a failure.
        if(w.hw.net==port::Link::Joining || w.hw.net==port::Link::Clock ||
           w.hw.net==port::Link::Fetching){
            CHECK(w.now-at<3000);return;
        }
        CHECK(w.hw.net==port::Link::Online);
        CHECK(w.hw.savedWifi && w.hw.online && w.weatherFresh() && !w.password[0]);
        CHECK(!sawWelcome && !w.giftQueued);
        w.change(P::Settings);w.act(A::GiftMode);CHECK(w.giftQueued&&w.giftChanged);
        go(450);break;
    case 31:
        CHECK(w.giftQueued&&!w.giftChanged&&w.hw.savedWifi);
        printf("RIG Gift Mode armed after saving Wi-Fi, favorites, dial and volume.\n");
        printf("RIG PASS session-only first, explicit opt-in, city confirmation and HTTP parsing with simulated radio.\n");
        fflush(stdout);step=99;break;
    case 40:
        CHECK(sawWelcome&&!w.giftQueued&&!w.giftChanged);
        CHECK(w.radio.selected==port::stationCount-1&&!w.radio.wanted&&!w.radio.sleepAt);
        CHECK(w.radio.count()==2&&w.radio.saved(0)&&w.radio.saved(port::stationCount-1));
        CHECK(w.hw.savedWifi && !w.voice && !countIn);
        CHECK(!board::voiceFailed());
        if(!board::voiceReady()||!w.weatherFresh())return;
        printf("RIG saved low and high stars, last dial and silent reboot OK\n");
        CHECK(w.hw.online && w.hw.weather.temp==5 && !w.hw.hasNote);
        w.act(A::Settings);w.act(A::Network);w.act(A::Forget);w.act(A::ConfirmForget);go(900);break;
    case 41:
        CHECK(w.hw.net==port::Link::Off && !w.hw.online && !w.hw.savedWifi);
        CHECK(!w.hw.weather.ready && !w.ssid[0] && !w.password[0] && !w.city[0] && !countIn);
        CHECK(w.volume==4 && w.brightness==7 && w.sensitivity==2 && !w.hw.learned && !w.voice);
        CHECK(w.hw.station[0] && std::strlen(w.hw.station)==17);
        w.manualAt=w.now;w.manualMinute=667;
        w.act(A::Campus);CHECK(!w.rememberCampus && !*w.password);
        w.act(A::CampusConnect);go(1150);break;
    case 42:
        CHECK(!w.hw.online && w.hw.net==port::Link::NoWifi && w.minutes()==667);
        go(2600);break;
    case 43:
        w.act(A::Campus);w.act(A::CampusConnect);go(1150);break;
    case 44:
        CHECK(w.manualAt<0 && w.hw.weather.offsetSeconds==-28800);
        printf("RIG manual clock survived failed registration and switched to Pacific after retry.\n");
        CHECK(w.hw.online && w.weatherFresh() && !w.hw.savedWifi && !*w.password);
        CHECK(!std::strcmp(w.ssid,"Stanford") && !std::strcmp(w.hw.weather.place,"Palo Alto, CA"));
        go(2600);break;
    case 45:
        w.act(A::Campus);w.act(A::CampusRemember);w.act(A::CampusConnect);go(1150);break;
    case 46:
        CHECK(w.hw.online && w.hw.savedWifi && !*w.password && w.weatherFresh());
        printf("RIG PASS campus test without password, session only, opt-in persistence and CA preset.\n");
        fflush(stdout);step=99;break;
    case 60:
        CHECK(!sawWelcome && !w.giftQueued);
        CHECK(w.hw.savedWifi && !w.voice && !countIn);
        CHECK(!board::voiceFailed());
        if(!board::voiceReady()||!w.weatherFresh())return;
        CHECK(w.radio.count()==2&&!w.radio.wanted);
        CHECK(w.hw.online && !std::strcmp(w.hw.weather.place,"Palo Alto, CA") && !*w.password);
        w.act(A::Settings);w.act(A::Network);w.act(A::Forget);w.act(A::ConfirmForget);go(1150);break;
    case 61:
        CHECK(w.hw.net==port::Link::Off && !w.hw.online && !w.hw.savedWifi && !*w.ssid);
        CHECK(w.volume==4 && w.brightness==7 && !countIn);
        w.change(P::Home);w.act(A::Voice);w.act(A::Enable);w.act(A::Back);
        CHECK(w.voice && w.page==P::Home);go(160);break;
    case 62:
        CHECK(w.voice && !w.hw.voiceSaveFailed && inputOn);
        savedChoice(true);nextBoot(5);
        printf("RIG PASS campus reconnect, Forget, then immediate voice save before power loss.\n");
        fflush(stdout);step=99;break;
    case 100:{
        const bool enabled=cycle==5 || cycle==6;
        CHECK(w.page==P::Home && w.voice==enabled && !w.radio.wanted && !w.wrapped);
        CHECK(!board::voiceFailed() && !w.hw.voiceSaveFailed);
        if(!board::voiceReady()){
            CHECK(!inputOn && !countIn && es[0x17]==0);
            CHECK(w.hw.mic==(enabled?port::Mic::Starting:port::Mic::Off));
            return;
        }
        go(360);break;
    }
    case 101:
        if(cycle==5 || cycle==6){
            savedChoice(true);
            CHECK(inputOn && countIn>0 && w.hw.mic==port::Mic::Waiting);
            if(cycle==5){
                w.act(A::Settings);w.act(A::Network);go(320);break;
            }
            w.command(port::Command::MuteMic);go(440);step=103;break;
        }
        CHECK(!w.voice && !inputOn && !countIn && es[0x14]==0 && es[0x17]==0);
        if(cycle==10){
            printf("RIG PASS invalid saved opt-in rejected on startup.\n");
            fflush(stdout);step=99;break;
        }
        savedChoice(false);
        if(cycle==9){
            nvs_handle_t h;
            CHECK(nvs_open("willow",NVS_READWRITE,&h)==ESP_OK);
            CHECK(nvs_set_u8(h,"voice_auto",0xff)==ESP_OK && nvs_commit(h)==ESP_OK);
            nvs_close(h);nextBoot(10);
            printf("RIG PASS touch mute survived power cycle, input and ADC off.\n");
            fflush(stdout);step=99;break;
        }
        CHECK(cycle==7 || cycle==8);
        w.act(A::Voice);w.act(A::Enable);go(280);step=104;break;
    case 102:
        CHECK(w.voice && !inputOn && es[0x14]==0 && w.page==P::Network);
        savedChoice(true);nextBoot(6);
        printf("RIG PASS automatic voice start after model readiness and temporary setup pause.\n");
        fflush(stdout);step=99;break;
    case 103:
        CHECK(!w.voice && !inputOn && !w.hw.voiceSaveFailed && es[0x17]==0);
        savedChoice(false);nextBoot(7);
        printf("RIG PASS voice resumed after pause and spoken mute cleared opt-in.\n");
        fflush(stdout);step=99;break;
    case 104:
        CHECK(inputOn && w.voice);savedChoice(true);
        if(cycle==7){bootPressed=true;go(1360);break;}
        w.act(A::Disable);go(260);step=106;break;
    case 105:
        bootPressed=false;
        CHECK(w.page==P::Home && !w.voice && !inputOn && es[0x17]==0);
        savedChoice(false);nextBoot(8);
        printf("RIG PASS spoken mute survived power cycle and BOOT hold revoked voice.\n");
        fflush(stdout);step=99;break;
    case 106:
        CHECK(!w.voice && !inputOn && es[0x17]==0 && !w.hw.voiceSaveFailed);
        savedChoice(false);nextBoot(9);
        printf("RIG PASS BOOT mute survived power cycle and Turn mic off revoked voice.\n");
        fflush(stdout);step=99;break;
    }
}
