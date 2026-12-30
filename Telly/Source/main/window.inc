    void radioIcon(int x,int y,Color bg){
        // Short aerial, brass dial, two grille slots, two rubber feet.
        for(int i=0;i<=13;i++)box(x+3+i,y+7-i/2,3,2,gold,1);
        box(x+16,y,3,3,gold,1);
        box(x+2,y+7,27,19,gold,4);box(x+4,y+9,23,15,bg,2);
        box(x+6,y+11,10,10,gold,5);box(x+8,y+13,6,6,bg,3);
        box(x+18,y+12,7,2,gold,1);box(x+18,y+17,7,2,gold,1);
        box(x+6,y+25,4,3,gold,1);box(x+21,y+25,4,3,gold,1);
    }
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
        if(w.hw.mic!=Mic::Listening && w.bannerEnd<=w.now){
            if(!w.hw.epoch&&w.manualAt<0)text(360,38,"Hi, I'm Telly",Font::title,milk);
            else date(360,34,milk);
        }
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
        if(w.radio.onAir()&&!w.active()){
            const auto &song=w.radio.track;
            box(253,110,216,52,navy,15);
            trackLine(263,song.artist[0]?131:142,song.title,Font::label,milk,196,true);
            if(song.artist[0])trackLine(263,152,song.artist,Font::hint,gold,196,true);
            hit(A::NowPlaying,253,110,216,54);
        }else button(w.active()?A::Timer:A::Weather,260,112,201,43,label,w.active()?gold:milk,navy,Font::body);
        const bool mic=w.voice && w.hw.mic!=Mic::Failed;
        box(264,174,132,37,navy,18);
        if(w.radio.wanted){
            box(254,174,144,37,navy,18);
            box(266,186,13,13,gold,3);
            std::snprintf(label,sizeof label,"Stop %s",w.radio.station().name);
            int room=mic?89:104;
            text(mic?327:334,198,size(label,Font::hint)>room?"Stop radio":label,Font::label,milk,true,room);
            if(mic)image(Image::mic,370,180);
            hit(A::AirStop,252,165,149,54);
        }else{
            image(Image::mic,273,180);
            if(!mic)for(int n=0;n<20;n++)box(273+n,180+n,3,3,gold);
            text(342,198,mic?(w.hw.mic==Mic::Starting?"Starting":"Hi, Telly"):"Voice off",Font::label,milk,true,97);
            hit(A::Voice,262,165,140,54);
        }
        // The cabin in the valley opens a room of its own.
        const int cabinTop=w.radio.onAir()&&!w.active()?165:156;
        hit(A::Nook,403,cabinTop,77,240-cabinTop);
        const float warm=.31f+.055f*motion::swing(w.now,3240);
        layer(Image::halo,{434,182,0,warm,warm},157);
        box(407,199,62,21,rgb(0x26354b),8);
        text(438,215,"Cabin",Font::hint,gold);
        static constexpr A nav[]={A::Weather,A::Timer,A::Radio,A::Games,A::Night};
        static constexpr const char *names[]={"Weather","Timer","Radio","Games","Night"};
        const Color base=rgb(0x143849);
        box(0,240,480,80,base);
        for(int i=0;i<5;i++){
            const int x=i*96,center=x+48;
            if(i)box(x,255,1,49,rgb(0x376578));
            const bool playing=i==2&&w.radio.wanted;
            if(playing){
                box(x+7,245,82,70,pine,16);
                levels(center-14,265,w.radio.level,gold);
            }else if(i==2)radioIcon(center-15,250,base);
            else image(Image(int(Image::weather)+(i>2?i-1:i)),center-15,250);
            text(center,305,names[i],Font::body,playing?gold:milk,true,89);
            hit(nav[i],x,240,96,80);
        }
    }
