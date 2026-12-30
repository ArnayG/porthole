    void home(){
        const int m=w.minutes();
        const bool evening=(m<0||m<390||m>=1020);
        image(evening?Image::evening:Image::sunrise,0,0);
        if(evening)for(int n=0;n<7;n++){
            float a=.26f+.17f*motion::swing(w.now,1760+401*n,487*n);
            static constexpr Point stars[]={{89,22},{43,70},{24,111},{216,19},{239,71},{460,41},{331,9}};
            layer(Image::spark,{float(stars[n].x),float(stars[n].y),0,a,a});
        }
        for(int i=0;i<3;i++){
            const float a=float((w.now+1333*i)%4000)/4000.f;
            const float s=.16f+a*.28f;
            layer(Image::puff,{416+13*a,164-29*a,20,s,s},int(206*(1-a)));
        }
        for(int i=0;i<34;i++){
            int y=int((i*73+w.now/(30+i%5*9))%220);
            int x=(i*173+int(13*motion::swing(w.now,4500+52*i,i*339)))%480;
            if(x>247 && x<464 && y<159)continue;
            dot(x,y,milk,233);dot(x+1,y,milk,180);dot(x,y+1,milk,190);
            if(i%3==1){dot(x+1,y+1,milk,245);dot(x-1,y,milk,155);}
        }
        image(Image::sill,0,214);
        auto &pal=w.pal;Story s=pal.scene;
        if(w.hw.talking())s=Story::Speak;
        else if(w.hw.mic==Mic::Listening)s=Story::Listen;
        cub(s,pal.age(w.now),129,108,1,true);
        box(7,7,46,44,rgb(0x18364a),19);image(Image::gear,17,16);
        hit(A::Settings,0,0,58,56);
        hit(A::Willow,58,0,192,240);
        hit(A::Willow,0,56,58,184);
        if(!w.hw.epoch&&w.manualAt<0)text(360,38,"Hi, I'm Telly",Font::title,milk);
        else date(360,34,milk);
        clock(360,104,milk,m);
        if(m>=0)hit(A::Clock,250,0,230,110);
        char label[42]{};
        if(w.active()){
            int secs=int((w.remaining()+999)/1000);
            char remaining[12];formatTimer(remaining,secs);
            std::snprintf(label,sizeof label,"%s %s",w.paused?"Paused":"Timer",remaining);
        }else if(w.weatherFresh()){
            auto &wx=w.hw.weather;std::snprintf(label,sizeof label,"%d %c   %s",displayTemp(wx.temp,w.celsius),w.celsius?'C':'F',condition(wx.code));
        }else std::snprintf(label,sizeof label,"%s",w.hw.weather.havePlace?"Weather":"Set up weather");
        button(w.active()?A::Timer:A::Weather,260,112,201,43,label,w.active()?gold:milk,navy,Font::body);
        const bool mic=w.voice && w.hw.mic!=Mic::Failed;
        box(264,174,132,37,navy,18);
        if(w.radio.wanted){
            levels(274,192,w.radio.level,gold);
            text(347,198,w.radio.station().name,Font::label,milk);
            hit(A::Radio,262,165,140,54);
        }else{
            image(Image::mic,273,180);
            if(!mic)for(int n=0;n<20;n++)box(273+n,180+n,3,3,gold);
            text(342,198,mic?(w.hw.mic==Mic::Starting?"Starting":"Hi, Telly"):"Voice off",Font::label,milk,true,97);
            hit(A::Voice,262,165,140,54);
        }
        // The cabin in the valley opens a room of its own.
        hit(A::Nook,403,156,77,84);
        const float warm=.31f+.055f*motion::swing(w.now,3240);
        layer(Image::halo,{434,182,0,warm,warm},157);
        box(407,199,62,21,rgb(0x26354b),8);
        text(438,215,"Cabin",Font::hint,gold);
        static constexpr A nav[]={A::Weather,A::Timer,A::Games,A::Night};
        static constexpr const char *names[]={"Weather","Timer","Games","Night"};
        box(0,240,480,80,rgb(0x143849));
        for(int i=0;i<4;i++){
            if(i)box(i*120,255,1,49,rgb(0x376578));
            image(Image(int(Image::weather)+i),i*120+45,250);
            text(i*120+60,305,names[i],Font::body,milk);
            hit(nav[i],120*i,240,120,80);
        }
    }
