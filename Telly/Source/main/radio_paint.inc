    void levels(int x,int y,int peak,Color fg){
        for(int i=0;i<5;i++){
            int size=3+(peak*((int(w.now/105)+i*7)%11+4))/68;
            box(x+6*i,y-size/2,4,size,fg,2);
        }
    }
    void airScreen(){
        const auto &r=w.radio;
        const bool on=r.wanted,live=r.status==Air::Playing;
        const Color wood=rgb(0x8a4531),panel=rgb(0x133c3c),brass=rgb(0xe1a454);
        box(0,0,480,320,navy);
        button(A::Back,9,7,72,45,"Back",dark,milk,Font::label);
        text(238,37,"Pine Radio",Font::title,gold);
        button(A::Network,382,7,89,45,"Wi-Fi",dark,w.hw.online?mint:gold,Font::label);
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
        text(161,103,r.station().name,Font::title,milk,false,105);
        text(358,101,r.station().place,Font::label,orange,true,172);
        for(int i=0;i<41;i++){
            const bool major=i%5==0;
            box(161+i*7,114,major?3:2,major?15:7,major?gold:brass,1);
        }
        const int mark=196+r.selected*105;
        box(mark-3,109,7,25,coral,3);
        const char *state=!w.hw.online?"Connect to Wi-Fi":w.hw.epoch<1609459200?"Syncing clock":
            r.status==Air::Failed?"Try another station":!on?"Choose a station":
            r.status==Air::Dialing?"Tuning in...":r.status==Air::Retry?"Reconnecting...":
            live?(w.hw.practiceOnly?"Preview only":
                  listening?"Say a command":ready?"Hey Telly, stop radio":
                  w.hw.mic==Mic::Failed?"Use touch to stop":w.voice?"Starting voice...":"Tap cub for voice"):"Buffering...";
        text(163,157,state,Font::label,on?mint:milk,false,232);
        if(on)levels(406,150,live?r.level:22,gold);
        for(int i=0;i<stationCount;i++){
            int x=22+147*i;
            box(x,183,142,49,wood,12);
            button(A(int(A::FirstStation)+i),x,179,142,47,stations[i].name,
                i==r.selected?gold:paper,navy,Font::body);
        }
        button(A::SoundDown,10,251,54,57,"-",dark,milk,Font::heading);
        char v[24];std::snprintf(v,sizeof v,"%d",w.volume);
        text(84,286,v,Font::body,milk);
        button(A::SoundUp,104,251,54,57,"+",dark,milk,Font::heading);
        if(r.sleepAt && r.sleepAt-w.now<=20000)std::snprintf(v,sizeof v,"Fading %ds",max(1,int((r.sleepAt-w.now+999)/1000)));
        else if(r.sleepAt)std::snprintf(v,sizeof v,"%d min left",max(1,int((r.sleepAt-w.now+59999)/60000)));
        else std::snprintf(v,sizeof v,"Sleep");
        button(A::AirNap,167,251,128,57,v,dark,r.sleepAt?gold:milk,Font::label);
        button(A::AirPlay,304,251,166,57,on?"Stop":!w.hw.online?"Set up Wi-Fi":r.status==Air::Failed?"Retry":"Listen",on?orange:gold,navy);
    }
