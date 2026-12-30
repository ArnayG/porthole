    void labelButton(A a,int i,const char* main,const char* below,Color card,Color ink){
        int x=8+i*157;
        box(x,248,150,64,card,15);
        text(x+75,275,main,Font::body,ink,true,144);
        text(x+75,299,below,Font::label,ink,true,144);
        hit(a,x,245,150,74);
    }
    void nook(){
        using namespace motion;
        image(Image::library,0,0);
        box(0,239,width,81,night);
        const int64_t now=w.now;
        const bool says=w.hw.talking();
        const int sip=int((now-w.sipAt)%8000);
        const bool drink=!says && now-w.sipAt<7050;
        const int leafTime=int((now-w.pageAt)%17400);
        for(int i=0;i<19;i++){
            int x=22+(169*i+round(5+5*swing(now,3011,i*347)))%185;
            int y=6+(i*37+int((now/(32+i%4*6))%138))%138;
            if(x>102&&x<116)continue;
            if(y>71&&y<85)continue;
            dot(x,y,milk,236);dot(x-1,y,milk,179);dot(x,y+1,milk,132);
        }
        // A page catches the light just as the cub looks up at you.
        cub(says?Story::Speak:drink?Story::Cocoa:Story::Rest,drink?sip:1250,115,109,.86f);
        float lower=drink?pulse(sip,260,840,5480,6230):0;
        layer(Image::tale,{113,208+12*lower,-2,.92f,.91f-.32f*lower});
        if(leafTime<980&&!drink){
            const float t=ease(leafTime,0,980);
            float k=cosf(t*3.141593f);
            if(fabsf(k)>.05f)layer(Image::pageCurl,{113+32*k,202-16*sinf(t*3.141593f),-6+7*k,.9f*k,.82f});
        }
        if(!drink){
            layer(Image::cup,{209,209,-4,.72f,.72f});
            for(int i=0;i<2;i++){
                float t=float((now+i*893)%1830)/1830;
                const float size=.17f+.16f*t;
                layer(Image::puff,{204+7*swing(now,2420,561*i),188-32*t,0,size,size},round(180-163*t));
            }
        }
        hit(A::PageTurn,1,52,178,187);hit(A::Cocoa,179,154,64,85);
        button(A::Back,9,6,66,43,"Back",navy,milk,Font::label);
        const bool study=w.session==Session::Study,tea=w.session==Session::Tea;
        const int x=353;
        if(w.active()){
            text(x,63,w.paused?"Paused":study?"Study time":tea?"Cocoa break":"Timer",Font::body,gold);
            char s[24];
            int n=int((w.remaining()+999)/1000);
            std::snprintf(s,sizeof s,"%02d:%02d",n/60,n%60);
            text(x,112,s,Font::big,milk);
            box(277,124,152,5,rgb(0x82514b),2);
            box(277,124,152-int(w.remaining()*152/(1000*w.duration)),5,gold,2);
        }else{
            text(x,68,"Fireside",Font::heading,gold);
            text(x,99,"Read with me?",Font::body,milk);
            if(w.chapters){
                char score[28];std::snprintf(score,sizeof score,"%d %s together",w.chapters,w.chapters==1?"session":"sessions");
                text(x,126,score,Font::hint,orange,true,197);
            }else text(x,125,"Tap the book or cup",Font::hint,orange);
        }
        for(int i=0;i<6;i++){
            float t=float((now+239*i)%1560)/1560;
            dot(291+(53*i+round(8*swing(now,1910,i*713)))%126,179-int(44*t),gold,round(201-180*t));
        }
        for(int i=-2;i<=2;i++){
            float h=.58f+.17f*swing(now,741+i*107,i*472)+.22f*(1-abs(i)*.5f);
            layer(Image::fire,{353.f+i*24,198-36*h,5*swing(now,970,i*513),.81f,h});
        }
        layer(Image::logs,{353,194,0,.93f,.96f});
        if(w.active()){
            labelButton(A::Pause,0,w.paused?"Resume":"Pause",study?"Focus":tea?"Break":"Timer",gold,navy);
            labelButton(A::Cancel,1,"Cancel","Timer",rust,milk);
        }else{
            labelButton(A::Study,0,"Focus","25 min",gold,navy);
            labelButton(A::Tea,1,"Break","5 min",leaf,milk);
        }
        labelButton(A::Breathe,2,"Breathe","1 min",dark,milk);
    }
    void breathing(){
        using namespace motion;
        const int elapsed=w.breathMillis(),t=elapsed%10000;
        const bool done=elapsed>=60000,in=t<4000;
        float fill=done?.18f:in?ease(t,0,4000):1-ease(t,4000,10000);
        const int64_t now=w.now;
        // The lamp rises on the inhale. Two light rings expand at different rates.
        const Color bg=rgb(0x101e37);
        box(0,0,width,height,bg);
        for(int i=0;i<44;i++){
            const int x=(69*i+17)%480,y=12+(23*i+17)%232;
            if(x>205&&x<451&&y<203)continue;
            dot(x,y,milk,round(112+83*swing(now,2360+21*i,317*i)));
            if(i%9==1)layer(Image::spark,{float(x),float(y),0,.22f,.22f},192);
        }
        button(A::Back,8,7,72,45,"Back",dark,milk,Font::label);
        const float x=143+2*swing(now,3700),y=177-60*fill;
        const float s=.83f+.34f*fill;
        const float halo=.74f+.55f*fill;
        layer(Image::halo,{x,y,0,halo,halo},round(137+112*fill));
        const float angle=4*swing(now,3430);
        layer(Image::lamp,{x,y,angle,s,s});
        layer(Image::lampFlame,{x,y+14*s,-angle,.66f*s,(.52f+.35f*fill+.07f*swing(now,440))*s});
        if(w.hw.talking())cub(Story::Speak,0,337,74,.46f);
        else{
            text(338,65,done?"All six breaths":"A quiet minute",Font::body,mint);
            char buf[24];
            if(!done)std::snprintf(buf,sizeof buf,"Round %d of 6",1+elapsed/10000);
            else std::snprintf(buf,sizeof buf,"Take your time.");
            text(338,94,buf,Font::label,orange);
        }
        text(340,160,done?"Nicely done":in?"Breathe in":"Breathe out",Font::heading,milk,true,243);
        for(int i=0;i<6;i++){
            bool lit=elapsed/10000>i;
            float a=!done&&elapsed/10000==i?.72f+.38f*fill:.79f;
            layer(Image::littleStar,{265.f+30*i,195,0,a,a},lit?255:elapsed/10000==i?187:70);
        }
        box(20,252,440,6,dark,3);box(20,252,440*elapsed/60000,6,gold,3);
        if(done)button(A::Breathe,136,266,208,49,"Go again",dark,gold);
        else text(240,294,"Follow the lantern at your own pace.",Font::body,mint,true,453);
    }
