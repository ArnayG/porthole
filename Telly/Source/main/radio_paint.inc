    void levels(int x,int y,int peak,Color fg){
        for(int i=0;i<5;i++){
            int size=3+(peak*((int(w.now/105)+i*7)%11+4))/68;
            box(x+6*i,y-size/2,4,size,fg,2);
        }
    }
    // Use Telly's own illustrated star for a saved preset. The idle button
    // traces the same ink line, leaving the center hollow.
    void radioStar(int x,int y,int id){
        auto &r=w.radio;
        const bool saved=r.saved(id);
        const int64_t elapsed=w.now-r.starAt;
        const int t=elapsed>=0&&elapsed<200?int(elapsed):200;
        if(saved){
            const float pop=id==r.starred&&t>=0&&t<200?(100-abs(t-100))*.0023f:0.f;
            layer(Image::pin,{float(x),float(y),pop*56,1+pop,1+pop});
        }else{
            const auto &im=atlas::images[Image::pin];
            auto colors=reinterpret_cast<const Color*>(art+im.rgb);
            auto alpha=art+im.mask;
            for(int v=0;v<36;v++)for(int u=0;u<36;u++){
                int i=v*36+u;
                int cover=clamp(365-(colors[i]>>11)*16,0,255);
                dot(x+u-18,y+v-18,milk,alpha[i]*(cover+1)>>8);
            }
        }
    }
    void radioTabs(){
        auto &r=w.radio;
        const bool dial=r.view==Guide::Dial;
        char s[32];
        button(A::Back,9,7,72,45,dial?"Back":"Dial",dark,milk,Font::label);
        bool focus=r.view==Guide::All||(dial&&!r.onlyFavorites);
        std::snprintf(s,sizeof s,"Stations %d",stationCount);
        button(A::AllStations,89,7,130,45,s,focus?mint:dark,focus?navy:milk,Font::label);
        std::snprintf(s,sizeof s,"Favorites %d",r.count());
        button(A::Favorites,226,7,148,45,s,focus?dark:gold,focus?milk:navy,Font::label);
        if(!dial&&r.wanted)button(A::AirStop,382,7,89,45,"Stop",orange,navy,Font::label);
        else button(A::Network,382,7,89,45,"Wi-Fi",dark,w.hw.online?mint:gold,Font::label);
    }
    void radioGuide(){
        const auto &r=w.radio;
        bool fav=r.view==Guide::Favorites;
        if(r.view==Guide::Genres){
            button(A::Back,9,7,72,45,"Back",dark,milk,Font::label);
            text(238,37,"Browse by genre",Font::title,gold);
            if(r.wanted)button(A::AirStop,382,7,89,45,"Stop",orange,navy,Font::label);
            else button(A::Favorites,373,7,98,45,"Favorites",dark,milk,Font::label);
            for(int i=0;i<genreCount;i++){
                const bool here=i==r.sheet;
                button(A(int(A::Genre)+i),9+i%3*156,61+i/3*51,150,45,genres[i],
                    here?gold:dark,here?navy:milk,Font::label);
            }
            return;
        }
        radioTabs();
        if(fav&&!r.count()){
            cub(Story::Rest,0,240,115,.52f,false,true);
            text(240,190,"Keep your favorites here",Font::title,milk);
            text(240,219,"Tap a star beside a station to save it.",Font::label,mint);
            button(A::AllStations,109,247,262,56,"Browse stations",gold,navy);
            return;
        }
        for(int i=0;i<perPage;i++){
            const int id=r.row(i);
            if(id<0)break;
            const bool current=id==r.selected;
            const auto &s=stations[id];
            int y=59+47*i;
            box(9,y,397,43,current?mint:dark,11);
            char n[12];std::snprintf(n,sizeof n,"%02d",id+1);
            if(current&&r.wanted)levels(20,y+22,r.level,pine);
            else text(34,y+27,n,Font::label,current?pine:gold);
            text(61,y+28,s.name,Font::body,current?navy:milk,false,173);
            text(319,y+27,s.style,Font::label,current?pine:mint,true,163);
            hit(A(int(A::Pick)+i),9,y,397,44);
            box(412,y,59,43,r.saved(id)?brassKey:dark,11);
            radioStar(441,y+21,id);
            hit(A(int(A::Save)+i),410,y,62,44);
        }
        if(fav&&r.pages()==1){
            text(240,278,"Tap a station to tune in.",Font::body,milk);
            text(240,302,r.count()==1?"Use Stations to add more favorites.":"Then swipe through your favorites.",Font::label,mint);
            return;
        }
        button(A::PrevStation,9,253,85,56,"<",dark,milk,Font::heading);
        button(A::NextStation,386,253,85,56,">",dark,milk,Font::heading);
        char label[40];
        if(fav){
            std::snprintf(label,sizeof label,"Favorites   %d / %d",r.sheet+1,r.pages());
            text(240,288,label,Font::body,gold);
        }else{
            std::snprintf(label,sizeof label,"%s   %d / %d",genres[r.sheet],r.sheet+1,genreCount);
            box(103,253,274,56,gold,14);
            text(251,287,label,Font::label,navy,true,227);
            hit(A::Genres,103,253,274,56);
            for(int i=0;i<3;i++)box(116,273+i*7,14,3,navy,1);
        }
    }
    static constexpr Color brassKey=rgb(0xfbd780);
    void airScreen(){
        const auto &r=w.radio;
        const bool on=r.wanted,live=r.status==Air::Playing;
        const Color wood=rgb(0x8a4531),panel=rgb(0x133c3c),brass=rgb(0xe1a454);
        box(0,0,480,320,navy);
        if(r.view!=Guide::Dial){radioGuide();return;}
        radioTabs();
        // Walnut surround, cloth speaker and a moving illuminated tuning scale.
        box(10,62,460,180,night,22);box(10,59,460,178,wood,21);
        box(13,59,454,171,rgb(0xb7633e),19);box(21,66,438,109,wood,15);
        box(25,70,430,102,panel,13);
        for(int row=0;row<11;row++)for(int col=0;col<13;col++)
            box(36+col*8+row%2*4,80+8*row,4,4,rgb(0x24615a),2);
        const bool ready=w.voice && (w.hw.mic==Mic::Waiting||w.hw.mic==Mic::Listening);
        const bool listening=w.hw.mic==Mic::Listening;
        cub(w.hw.talking()?Story::Speak:listening?Story::Listen:Story::Rest,0,87,
            119-(live?r.level/18:0),.484f,false,true);
        if(on)hit(A::Listen,26,70,119,100);
        box(146,76,3,88,rgb(0x326056),1);
        int left=w.now-r.tunedAt<170?170-int(w.now-r.tunedAt):0;
        int offset=left>0&&left<=170?r.dir*left*left/1950:0;
        text(161+offset,98,r.station().name,Font::title,milk,false,218);
        text(161+offset,121,r.station().style,Font::label,orange,false,218);
        box(394,76,54,48,r.saved(r.selected)?brassKey:rgb(0x23615c),13);
        radioStar(421,100,r.selected);hit(A::Star,389,70,66,59);
        for(int i=0;i<stationCount;i++){
            const bool major=i%4==0;
            box(161+i*280/(stationCount-1),131,2,r.saved(i)?11:major?9:5,r.saved(i)?milk:major?gold:brass,1);
        }
        int mark=clamp(161+r.selected*280/(stationCount-1)-offset,157,445);
        box(mark-3,127,7,17,coral,3);
        const char *state=!w.hw.online?"Connect to Wi-Fi":w.hw.epoch<1609459200?"Syncing clock":
            r.status==Air::Failed?"Try another station":!on?"Swipe to tune":
            r.status==Air::Dialing?"Tuning in...":r.status==Air::Retry?"Reconnecting...":
            live?(w.hw.practiceOnly?"Preview only":
                  listening?"Say a command":ready?"Hey Telly, stop radio":
                  w.hw.mic==Mic::Failed?"Use touch to stop":w.voice?"Starting voice...":"Tap cub for voice"):"Buffering...";
        text(161,163,state,Font::label,on?mint:milk,false,232);
        if(on)levels(406,157,live?r.level:22,gold);
        // Keep the two broad, tactile controls usable without swiping.
        box(22,183,97,49,wood,12);box(361,183,97,49,wood,12);
        button(A::PrevStation,22,179,97,47,"< Prev",paper,navy,Font::label);
        button(A::NextStation,361,179,97,47,"Next >",paper,navy,Font::label);
        char v[36];
        if(r.onlyFavorites)std::snprintf(v,sizeof v,"Favorite  %d / %d",r.rank(r.selected)+1,r.count());
        else std::snprintf(v,sizeof v,"%02d   %s",r.selected+1,genres[r.selected/perPage]);
        box(126,179,228,47,wood,12);
        text(r.onlyFavorites?240:251,208,v,Font::label,milk,true,195);
        hit(r.onlyFavorites?A::Favorites:A::Genres,126,179,228,47);
        if(!r.onlyFavorites)for(int i=0;i<3;i++)box(138,194+i*7,12,3,gold,1);
        button(A::SoundDown,10,251,54,57,"-",dark,milk,Font::heading);
        std::snprintf(v,sizeof v,"%d",w.volume);
        text(84,286,v,Font::body,milk);
        button(A::SoundUp,104,251,54,57,"+",dark,milk,Font::heading);
        if(r.sleepAt && r.sleepAt-w.now<=20000)std::snprintf(v,sizeof v,"Fading %ds",max(1,int((r.sleepAt-w.now+999)/1000)));
        else if(r.sleepAt)std::snprintf(v,sizeof v,"%d min left",max(1,int((r.sleepAt-w.now+59999)/60000)));
        else std::snprintf(v,sizeof v,"Sleep");
        button(A::AirNap,167,251,128,57,v,dark,r.sleepAt?gold:milk,Font::label);
        button(A::AirPlay,304,251,166,57,on?"Stop":!w.hw.online?"Set up Wi-Fi":r.status==Air::Failed?"Retry":"Listen",on?orange:gold,navy);
    }
