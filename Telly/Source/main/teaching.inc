    void meter(int x,int y,int width){
        const int n=clamp(w.hw.signal,0,100);
        for(int j=0;j<16;j++){
            const int r=width/16;const int h=8+j;
            box(x+j*r,y-h/2,r-3,h,j*100<16*n?(j<14?leaf:rust):mint,3);
        }
    }
    void setupVoice(){
        head("Hi, Telly");
        const auto m=w.hw.mic;
        if(!w.voice){
            cub(Story::Rest,700,86,110,.64f);
            text(305,90,m==Mic::Failed?"Voice unavailable":"Microphone off",Font::title,navy,true,300);
            text(305,124,"Ask for weather, a timer",Font::body,pine,true,310);
            text(305,149,"or stop the radio.",Font::body,pine,true,310);
            text(305,181,"Your voice stays on this TV.",Font::label,pine);
            text(240,226,w.hw.voiceSaveFailed?"Mute not saved. Check after restart.":
                "Enable once. I'll remember next time.",Font::label,w.hw.voiceSaveFailed?rust:navy);
            pair(A::Help,"Phrases",A::Enable,"Enable voice");return;
        }
        const char* tip=w.hw.voiceSaveFailed?"Voice on. Setting not saved.":m==Mic::Starting?"Getting ready...":m==Mic::Listening?"Ask me now":w.radio.wanted?"Say Hey Telly, stop radio":w.hw.learned?"Hi, Telly or your phrase":"Say Hi, Telly. Wait for my paw.";
        text(240,83,tip,Font::body,navy,true,460);
        meter(66,103,350);
        const char *level=w.sensitivity==0?"Normal":w.sensitivity==1?"High":"Max";
        char s[28];std::snprintf(s,sizeof s,"Sensitivity     %s",level);
        button(A::Sense,13,125,228,51,s,milk,navy,Font::label);
        button(A::Listen,250,125,217,51,"Listen once",gold);
        button(A::Teach,13,185,454,54,"Teach or test a wake phrase",leaf,milk);
        pair(A::Help,"Phrases",A::Disable,"Turn mic off");
    }
    void training(){
        using L=Lesson;
        auto step=w.lesson;
        const bool active=recording(step);
        const bool saving=step==L::Save||step==L::Forget;
        head(w.hw.practiceOnly?"Voice demo":"Wake phrase",navy,!saving);
        if(w.eraseQuestion){
            cub(Story::Rest,0,88,118,.58f);
            text(311,96,"Erase your phrase?",Font::title,navy,true,300);
            text(310,137,"Hi, Telly will still work.",Font::body,pine,true,300);
            text(240,221,"Your other settings stay the same.",Font::label,navy);
            pair(A::CancelWake,"Cancel",A::ForgetWake,"Erase",mint,rust);return;
        }
        if(saving){text(240,165,step==L::Save?"Saving...":"Erasing...",Font::heading,navy);return;}
        if(active){
            const int age=int(w.now-w.lessonSince);
            const bool go=age>=440;
            cub(go?Story::Listen:Story::Rest,0,106,134,.76f);
            text(340,99,!go?"Get ready":w.hw.practiceOnly?"Simulating":"Say it now",Font::heading,navy,true,236);
            text(340,134,step==L::Check?"Practice only":step==L::First?"First take":"Second take",Font::body,pine);
            meter(228,168,224);
            box(231,199,214,7,mint,3);
            box(231,199,214*clamp(5600-age,0,5600)/5600,7,leaf,3);
            button(A::CancelWake,13,251,454,57,"Cancel",milk,navy);
            return;
        }
        const int count=w.takes;
        const bool custom=w.hw.learned;
        const char *title=count==2?"Two takes ready":count?"One more time":custom?"Personal phrase on":"Teach me a hello";
        const char *help=count==2?"Save the pattern on this TV?":count?"Repeat your phrase after the cue.":"Try a short phrase like Hey, Telly.";
        text(240,86,title,Font::title,navy,true,454);
        text(240,117,w.feedback[0]?w.feedback:help,Font::body,pine,true,452);
        text(240,145,w.hw.practiceOnly?"Preview only. No microphone or saving.":count==2?"The pattern stays. The audio is discarded.":"Two takes. No audio leaves this TV.",Font::label,navy);
        if(w.hw.learnAvailable){
            button(count==2?A::KeepWake:A::Take,13,169,454,59,count==2?"Save my phrase":count?"Record take 2":"Record take 1",pine,milk);
        }else text(240,205,"Personal setup unavailable.",Font::body,rust);
        if(count||custom){
            pair(A::TryWake,"Practice",count?A::CancelWake:A::ForgetWake,count?"Start over":"Erase phrase",gold,count?leaf:rust);
        }else button(A::TryWake,13,251,454,57,"Practice Hi, Telly",gold,navy);
    }
