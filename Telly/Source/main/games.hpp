#pragma once
#include <cstdint>
namespace port {
// All games run on monotonic time. Scores live in RAM for the session.
enum class Game { Flight, Pairs, Lights, Fishing, Stack, Trail };
enum class Stage { Ready, Play, Pause, Reward, End };
struct Arcade {
    Game kind=Game::Flight;
    Stage stage=Stage::Ready;
    uint32_t random=0x16fa0b31;
    int bestFlight=0,fewest=0,furthest=0;
    int elapsed=0,score=0,steps=0,round=1;
    int64_t last=0;
    int effectUntil=0,latest=0;
    static constexpr int length=30000;
    struct Drift {
        bool live=false,storm=false;
        int at=0,speed=0,y=0;
        int x(int t)const{return 508-(t-at)*speed/1000;}
    } objects[5]{};
    int goal=181,spawn=0,slot=0,launched=0;
    float altitude=181,velocity=0;
    int8_t cards[12]{};
    int first=-1,second=-1,matched=0,hideAt=0;
    uint16_t lit=0,start=0;
    int hint=-1;
    static constexpr uint16_t all=511;
    uint32_t choose(unsigned n){
        random^=random<<13;random^=random>>17;random^=random<<5;
        return random%n;
    }
    static constexpr uint16_t neighborhood(int cell){
        unsigned b=1u<<cell;
        return uint16_t((b|(b<<3)|(b>>3)|(cell%3==0?0:b>>1)|(cell%3==2?0:b<<1))&all);
    }
    static uint16_t apply(uint16_t state,unsigned moves){
        for(int i=0;i<9;++i)if(moves&(1u<<i))state^=neighborhood(i);
        return state;
    }
    // Find a solution for this state, never a fixed hint recorded at startup.
    static int suggest(uint16_t state){
        for(unsigned mask=1;mask<=all;mask++)if(apply(state,mask)==all)
            for(int i=0;i<9;i++)if(mask&(1u<<i))return i;
        return -1;
    }
    #include "winter_games.inc"
    void select(Game g){kind=g;stage=Stage::Ready;round=1;steps=score=0;}
    void begin(int64_t now,bool next=false){
        stage=Stage::Play;elapsed=steps=0;last=now;effectUntil=0;latest=hideAt=0;
        random^=uint32_t(now);if(!random)random=0x171213;
        if(kind==Game::Flight){
            score=launched=spawn=slot=0;goal=181;altitude=181;velocity=0;
            for(auto &item:objects)item={};
        }else if(kind==Game::Pairs){
            score=matched=hideAt=0;first=second=-1;
            for(int i=0;i<12;i++)cards[i]=int8_t(i/2);
            for(int i=11;i>0;--i){
                int j=int(choose(i+1));auto a=cards[i];cards[i]=cards[j];cards[j]=a;
            }
        }else if(kind==Game::Fishing){
            score=streak=0;fish=mitten=hitIce=-1;surfaceFish();
        }else if(kind==Game::Stack){
            score=placedAt=offcut=slideSide=cleanDrops=0;shelves[0]={155,170};
        }else if(kind==Game::Trail){
            round=next&&round<levels?round+1:1;resetTrail();
        }else{
            round=next && round<8?round+1:1;
            unsigned flips=0;
            for(int n=0;n<round;){
                unsigned bit=1U<<choose(9);if(flips&bit)continue;
                flips|=bit;++n;
            }
            start=lit=apply(all,flips);
            hint=-1;
        }
    }
    void pause(){if(stage==Stage::Play)stage=Stage::Pause;}
    void resume(int64_t now){if(stage==Stage::Pause){stage=Stage::Play;last=now;}}
    void finish(){
        stage=Stage::Reward;effectUntil=elapsed+750;
        if(kind==Game::Fishing && score>bestFish)bestFish=score;
        if(kind==Game::Stack && score>bestStack)bestStack=score;
        if(kind==Game::Flight && score>bestFlight)bestFlight=score;
        if(kind==Game::Pairs && (!fewest || steps<fewest))fewest=steps;
        if(kind==Game::Lights && round>furthest)furthest=round;
    }
    void steer(int y){
        if(stage==Stage::Play && kind==Game::Flight)goal=y<86?86:y>286?286:y;
    }
    void flight(int dt){
        // Integrate a damped steering spring with a short fixed upper step.
        const float s=dt*.001f;
        velocity+=((float(goal)-altitude)*140.f-21.f*velocity)*s;
        if(velocity>540.f)velocity=540.f;
        if(velocity< -540.f)velocity=-540.f;
        altitude+=velocity*s;
        if(altitude<84){altitude=84;velocity=0;}
        if(altitude>288){altitude=288;velocity=0;}
        if(elapsed>=spawn && spawn<length-2000){
            auto &o=objects[slot];
            o.live=true;o.storm=launched%4==3;
            o.y=launched?(96+int(choose(4))*60):180;
            o.at=elapsed;o.speed=183+elapsed/345;
            slot=(slot+1)%5;launched++;
            spawn=elapsed+1100-elapsed/90;
        }
        for(auto &o:objects)if(o.live){
            const int dx=o.x(elapsed)-92,dy=o.y-int(altitude);
            if(dx*dx+dy*dy<(o.storm?34*34:39*39)){
                o.live=false;latest=o.storm?-1:1;
                score+=latest;if(score<0)score=0;
                effectUntil=elapsed+440;
            }else if(dx< -155)o.live=false;
        }
        if(elapsed>=length)finish();
    }
    void press(int i){
        if(stage!=Stage::Play || i<0)return;
        if(kind==Game::Trail&&i<8)slide(i%4);
        else if(kind==Game::Fishing)catchFish(i);
        else if(kind==Game::Stack&&i==0)dropBlock();
        else if(kind==Game::Pairs && i<12){
            if(hideAt || first==i || matched&(1<<i))return;
            if(first<0){first=i;return;}
            ++steps;second=i;
            if(cards[first]==cards[second]){
                matched|=(1<<first)|(1<<second);
                first=second=-1;++score;
                if(matched==4095)finish();
            }else hideAt=elapsed+810;
        }else if(kind==Game::Lights && i<9){
            lit^=neighborhood(i);++steps;hint=-1;
            if(lit==all)finish();
        }
    }
    void update(int64_t now){
        const auto elapsedSince=now-last;
        last=now;
        if(elapsedSince<=0)return;
        if(stage==Stage::Reward){
            if(elapsedSince>=effectUntil-elapsed)stage=Stage::End;
            else elapsed+=int(elapsedSince);
            return;
        }
        if(stage!=Stage::Play)return;
        if(kind==Game::Flight){
            // Backgrounded preview tabs and long system stalls pause fairly.
            if(elapsedSince>750){pause();return;}
            int dt=int(elapsedSince);
            while(dt>0 && stage==Stage::Play){
                const int sub=dt>12?12:dt;
                elapsed+=sub;flight(sub);dt-=sub;
            }
        }else if(kind==Game::Trail){
            if(sliding){
                if(elapsedSince>=sliding-elapsed){sliding=elapsed=0;oldBear=bear;}
                else elapsed+=int(elapsedSince);
            }
        }else if(kind==Game::Fishing||kind==Game::Stack){
            if(elapsedSince>750){pause();return;}
            elapsed+=int(elapsedSince);
            if(kind==Game::Fishing){
                if(elapsed>=length)finish();
                else if(elapsed>=dive){
                    if(fish>=0)streak=0;
                    surfaceFish();
                }
            }else if(elapsed-placedAt>50000){
                // An idle stack can wait indefinitely without overflowing the math.
                pause();elapsed=placedAt;
            }
        }else if(hideAt){
            if(elapsedSince>=hideAt-elapsed){
                first=second=-1;elapsed=hideAt=0;
            }else elapsed+=int(elapsedSince);
        }
    }
};
}
