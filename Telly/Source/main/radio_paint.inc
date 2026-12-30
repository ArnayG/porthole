    // Track labels keep their type size. Clip every pixel to the window
    // so a long line cannot paint over the star, the cub or another action.
    int trackWidth(const char *s,Font f){
        int widthPx=0;
        for(const char *p=s;*p;p++)widthPx+=letter(titles::base(*p),f).advance;
        return widthPx;
    }
    void trackLine(int x,int y,const char *s,Font f,Color color,int span,bool center=false){
        const int widthPx=trackWidth(s,f);
        int offset=0;
        if(widthPx>span){
            const int travel=widthPx-span;
            const int step=40; // ms per pixel
            const int t=int((w.now-w.radio.trackSince)%(travel*step+3400));
            offset=clamp((t-1750)/step,0,travel);
        }else if(center)offset=-(span-widthPx)/2;
        int pen=x-offset;
        for(;*s&&pen<x+span;++s){
            const unsigned char ch=*s;
            const auto &g=letter(titles::base(ch),f);
            const int xx=pen+g.x;
            const int lo=max(0,x-xx),hi=min(g.w,x+span-xx);
            if(hi>lo){
                for(int b=0;b<g.h;b++)for(int a=lo;a<hi;a++)
                    dot(xx+a,y+b+g.y,color,art[g.offset+b*g.w+a]);
                if(ch>=192)accent(ch,pen+g.advance/2,y+g.y-2,y,x,x+span,color);
            }
            pen+=g.advance;
        }
    }
    void accent(unsigned char ch,int center,int top,int base,int left,int right,Color c){
        static constexpr char marks[]="`'^~:* c`'^:`'^: ~`'^~: /`'^:'  ";
        int mark=ch==255?':':marks[ch&31];
        if(mark==' ')return;
        // Three rows of five pixels, clipped with the parent letter.
        int mask=mark==39?0x0864:mark=='`'?0x2184:mark=='^'?0x1151:
                 mark=='~'?0x22c0:mark==':'?0x2940:mark=='c'?0x1066:
                 mark=='/'?0x0888:0x1144;
        if(mark=='c')top=base+4;
        for(int i=0;i<15;i++){
            int u=center+2-i%5;
            if(u>=left&&u<right&&(mask&(1<<i)))dot(u,top-i/5,c,248);
        }
    }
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
    // The same cabinet surrounds both the compact player and the large
    // print view. All coordinates below are native to the 480 x 320 glass.
    static constexpr Color bezel=rgb(0x4f271e),brass=rgb(0xe1af65),
        glass=rgb(0x123a39),edge=rgb(0x092929),cream=rgb(0xffedc4);
    void walnut(){
        box(6,60,468,258,night,21);
        box(6,57,468,257,bezel,21);
        box(8,57,464,252,rgb(0xe29454),19);
        box(9,60,462,247,rgb(0xa15130),18);
        // Subtle changes in grain, kept off the text and metalwork.
        for(int y=63;y<304;y+=4){
            int start=14+(y*59)%119;
            for(int k=0;k<3;k++,start+=134)
                box(start,y,min(465-start,50+(y*17+k*13)%67),1,(y&4)?rgb(0x914127):rgb(0xb96239));
        }
        box(16,65,448,111,bezel,14);
        box(18,66,444,107,brass,12);
        box(20,68,440,103,edge,10);
        box(22,71,436,98,glass,9);
        // Basket weave and the narrow gold divider surrounding Telly.
        box(23,71,95,97,rgb(0x67381f),8);
        for(int i=0;i<15;i++)for(int j=0;j<15;j++){
            const int x=26+6*j,y=74+6*i;
            box(x,y,5,5,rgb(0x965f37),1);
            if((i+j)&1)box(x+1,y,2,5,rgb(0xdcae72));
            else box(x,y+1,5,2,rgb(0xb78153));
        }
        box(116,68,6,103,bezel);box(117,68,3,103,brass);box(117,68,1,103,cream);
        box(124,71,323,1,rgb(0x38605a));
        const auto &r=w.radio;
        cub(w.hw.talking()?Story::Speak:w.hw.mic==Mic::Listening?Story::Listen:Story::Rest,
            0,70,121-(r.status==Air::Playing?r.level/20:0),.436f,false,true);
        if(r.wanted)hit(A::Listen,18,66,104,107);
    }
    void tuneKnob(int x,int d){
        // Stepped ivory rim, brass ferrule, engraved arrow.
        const int y=205;
        auto disc=[&](int radius,int below,Color c){
            box(x-radius,y-radius+below,2*radius+1,2*radius+1,c,radius);
        };
        disc(30,3,bezel);disc(30,0,rgb(0x612e1c));
        disc(28,0,brass);disc(26,0,bezel);
        disc(24,1,rgb(0xb98145));disc(23,-1,cream);
        disc(20,-1,rgb(0xd4a060));disc(19,-2,rgb(0xffe5af));
        for(int j=-8;j<=8;j++)box(x+d*(5-abs(j))-2,y+j-3,5,3,bezel,1);
        hit(d<0?A::PrevStation:A::NextStation,x-34,176,68,64);
    }
    void tuningScale(bool large){
        const auto &r=w.radio;
        box(87,178,306,58,bezel,10);box(89,179,302,54,brass,8);
        box(91,181,298,50,edge,6);box(93,184,294,45,glass,5);
        int left=clamp(170-int(w.now-r.tunedAt),0,170);
        const int offset=r.dir*left*left/1950;
        for(int i=0;i<stationCount;i++){
            int x=104+i*272/(stationCount-1);
            const bool major=i==0||((i+1)%10==0);
            const int h=major?13:((i+1)%5==0?10:6);
            box(x,186,2,h,r.saved(i)?milk:major?gold:brass);
            if(major&&large){
                char number[5];std::snprintf(number,sizeof number,"%02d",i+1);
                text(x,222,number,Font::hint,cream);
            }
        }
        box(102,201,276,1,rgb(0x977543));
        int mark=clamp(105+r.selected*272/(stationCount-1)-offset,100,380);
        box(mark-1,184,3,large?24:18,rgb(0xff6046),1);
        for(int i=0;i<=4;i++)box(mark-5+i,183+i,11-i*2,1,coral);
        if(!large){
            char s[42];
            if(r.onlyFavorites)std::snprintf(s,sizeof s,"Favorite  %d / %d",r.rank(r.selected)+1,r.count());
            else std::snprintf(s,sizeof s,"%02d    %s",r.selected+1,genres[r.selected/perPage]);
            text(244,223,s,Font::label,milk,true,230);
            for(int i=0;i<3;i++)box(106,208+i*5,13,2,gold,1);
        }
        hit(r.onlyFavorites?A::Favorites:A::Genres,88,177,304,61);
        tuneKnob(50,-1);tuneKnob(430,1);
    }
    void pianoKey(A action,int x,int wide,const char *s,bool stop=false){
        const bool symbol=wide<70;
        box(x,245,wide,60,rgb(0x25181a),8);
        box(x+1,245,wide-2,57,stop?rust:rgb(0xac7645),7);
        box(x+1,244,wide-2,52,stop?rgb(0xc1462f):cream,7);
        box(x+5,245,wide-10,2,stop?rgb(0xf38d6b):milk,1);
        text(x+wide/2,277,s,symbol?Font::heading:Font::body,stop?milk:bezel,true,wide-8);
        hit(action,x,244,wide,64);
    }
    void airControls(){
        const auto &r=w.radio;char v[36];
        box(17,241,446,65,bezel,10);
        pianoKey(A::SoundDown,19,52,"-");
        text(92,266,"VOL",Font::hint,gold);
        std::snprintf(v,sizeof v,"%d",w.volume);
        text(92,290,v,Font::body,milk);
        pianoKey(A::SoundUp,114,52,"+");
        if(r.sleepAt&&r.sleepAt-w.now<=20000)std::snprintf(v,sizeof v,"Fading %ds",max(1,int((r.sleepAt-w.now+999)/1000)));
        else if(r.sleepAt)std::snprintf(v,sizeof v,"%d min left",max(1,int((r.sleepAt-w.now+59999)/60000)));
        else std::snprintf(v,sizeof v,"Sleep");
        pianoKey(A::AirNap,170,135,v);
        pianoKey(A::AirPlay,309,152,r.wanted?"Stop":!w.hw.online?"Set up Wi-Fi":r.status==Air::Failed?"Retry":"Listen",r.wanted);
    }
    int lineBreak(const char *song,Font font,int span){
        const int full=trackWidth(song,font);
        if(full<=span)return 0;
        int left=0,error=full,best=-1;
        for(int j=0;song[j]&&left<=span;j++){
            const int widthPx=letter(titles::base(song[j]),font).advance;
            const int right=full-left-widthPx;
            if(song[j]==' '&&right<=span&&abs(left-right)<error){
                best=j;error=abs(left-right);
            }
            left+=widthPx;
        }
        return best;
    }
    Font artistFont(int span){
        const char *s=w.radio.track.artist;
        return trackWidth(s,Font::body)>span&&trackWidth(s,Font::label)<=span?Font::label:Font::body;
    }
    void bigSong(){
        const auto &r=w.radio;
        button(A::Back,9,7,72,45,"Dial",dark,milk,Font::label);
        levels(92,29,r.level,mint);
        text(259,37,r.station().name,Font::title,milk,true,266);
        box(408,7,63,45,r.saved(r.selected)?brassKey:dark,12);
        radioStar(439,29,r.selected);hit(A::Star,406,5,66,49);
        // Keep two balanced lines stationary where they fit. Reserve
        // the artist's line even when the title is unusually long.
        constexpr int span=318;
        const char *song=r.track.title;
        const bool who=r.track.artist[0]!=0;
        Font font=Font::heading;
        int best=lineBreak(song,font,span);
        if(best<0){font=Font::title;best=lineBreak(song,font,span);}
        if(best>0){
            char first[sizeof r.track.title];
            std::memcpy(first,song,best);first[best]=0;
            trackLine(131,who?100:113,first,font,milk,span,true);
            trackLine(131,who?131:145,song+best+1,font,milk,span,true);
        }else trackLine(131,who?114:130,song,font,milk,span,true);
        if(who)trackLine(131,best>0?158:146,r.track.artist,artistFont(span),gold,span,true);
        hit(A::NowPlaying,124,66,335,107);
    }
    void airScreen(){
        const auto &r=w.radio;
        const bool on=r.wanted,live=r.status==Air::Playing;
        box(0,0,480,320,navy);
        if(!r.player()){radioGuide();return;}
        const bool large=r.view==Guide::Song&&r.onAir();
        walnut();tuningScale(large);airControls();
        if(large){bigSong();return;}
        radioTabs();
        const bool ready=w.voice && (w.hw.mic==Mic::Waiting||w.hw.mic==Mic::Listening);
        const bool listening=w.hw.mic==Mic::Listening;
        if(r.onAir()){
            hit(A::NowPlaying,124,66,262,107);
            if(r.track.artist[0])hit(A::NowPlaying,386,132,68,40);
            const auto &t=r.track;
            const bool wide=trackWidth(t.title,Font::title)>248;
            const int split=wide?lineBreak(t.title,Font::body,248):0;
            levels(135,split>0?84:89,r.level,mint);
            text(171,split>0?90:95,listening?"Listening...":r.station().name,Font::label,mint,false,213);
            if(split>0){
                char first[sizeof t.title];
                std::memcpy(first,t.title,split);first[split]=0;
                trackLine(135,113,first,Font::body,milk,248);
                trackLine(135,134,t.title+split+1,Font::body,milk,248);
            }else trackLine(135,t.artist[0]?126:135,t.title,wide?Font::body:Font::title,milk,248);
            if(t.artist[0])trackLine(135,split>0?157:154,t.artist,split>0?Font::label:artistFont(311),gold,311);
        }else{
            text(135,101,r.station().name,Font::title,milk,false,248);
            text(135,127,r.station().style,Font::label,orange,false,248);
            const char *state=!w.hw.online?"Connect to Wi-Fi":w.hw.epoch<1609459200?"Syncing clock":
                r.status==Air::Failed?"Try another station":!on?"Swipe to tune":
                r.status==Air::Dialing?"Tuning in...":r.status==Air::Retry?"Reconnecting...":
                live?(w.hw.practiceOnly?"Preview only":
                      listening?"Say a command":ready?"Hey Telly, stop radio":
                      w.hw.mic==Mic::Failed?"Use touch to stop":w.voice?"Starting voice...":"Tap cub for voice"):"Buffering...";
            text(135,155,state,Font::label,on?mint:milk,false,250);
            if(on)levels(408,149,live?r.level:22,gold);
        }
        box(394,79,54,48,r.saved(r.selected)?brassKey:rgb(0x245953),12);
        radioStar(421,103,r.selected);hit(A::Star,389,70,66,61);
    }
