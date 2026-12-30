    // The paper box and bow use only native shapes. Existing snow, spark,
    // paw and cub layers are shared with the clock and games.
    void winterSky(int age){
        image(Image::evening,0,0);
        for(int i=0;i<58;i++){
            const int y=(i*73+age/(18+i%6*6))%220;
            const int x=(i*137+age/(100+i))%480;
            int size=i%4?2:3;
            box(x,y,size,size,milk,1);
        }
        for(int i=0;i<11;i++){
            int x=i*47+5;
            int y=9+min(i,10-i)*3;
            if(i>1&&i<9)continue;
            float a=.34f+.14f*motion::swing(age,1250,i*132);
            layer(Image::spark,{float(x+5),float(y+14),0,a,a});
        }
    }
    void present(int t){
        using namespace motion;
        winterSky(t);
        const float opening=ease(t,1200,1950);
        const float rise=ease(t,1470,2120);
        const int rock=motion::round(6*swing(t,310)*pulse(t,180,520,1180,1510));
        const int x=240+rock;
        const int bounce=motion::round(19*pulse(t,1550,1920,1920,2390));
        const int y=205+motion::round(6*pulse(t,880,1190,1190,1410));
        const Color red=rgb(0xd54136),shadow=rgb(0x7d2929),ribbon=rgb(0xffc951);
        if(rise>0){
            int top=302-motion::round(161*rise)-bounce;
            layer(Image::torso,{240.f,float(top+89)});
            layer(Image::collar,{240.f,float(top+62)});
            cub(w.hw.talking()?Story::Speak:Story::Rest,t,240,top,1.02f,false,true);
            pop({240,171},t-1570,Image::spark,23,164);
            pop({240,165},t-2020,Image::flake,14,201);
            pop({240,158},t-4100,Image::love,11,140);
        }
        box(0,224,480,96,rgb(0xcce6f2));
        shade(101,278,299,48,milk,255);shade(397,303,349,60,blue,255);
        shade(240,295,147,13,navy,42);
        // Folded red paper, ribbon and embroidered snowflakes.
        box(x-113,y,226,300-y,shadow,9);
        box(x-110,y+2,220,292-y,red,7);
        box(x-110,y+3,220,9,rust,3);
        for(int d:{-1,1}){
            box(x+d*20-2,y,5,297-y,shadow);
            layer(Image::flake,{float(x+d*66),float(y+50),float(d*8),.74f,.74f});
            for(int i=0;i<4;i++)box(x+d*(i%2?94:37)-2,y+(i<2?25:71),5,5,paper,2);
        }
        box(x-18,y,36,296-y,ribbon);
        box(x-15,y,4,296-y,cream);box(x+11,y,4,296-y,cream);
        if(opening<1){
            // The lid lifts, arcs to the left, then drops beyond the frame.
            int cx=x-motion::round(388*opening*opening);
            int h=y-30-motion::round(460*opening-534*opening*opening);
            box(cx-126,h,252,40,shadow,8);
            box(cx-123,h+3,246,31,red,6);
            box(cx-116,h+5,232,3,rgb(0xff8a57),1);
            box(cx-21,h+1,42,35,ribbon);
            for(int sign:{-1,1}){
                shade(cx+sign*36,h-22,33,23,shadow,255);
                shade(cx+sign*36,h-24,31,21,ribbon,255);
                shade(cx+sign*37,h-22,20,11,rust,255);
                shade(cx+sign*36,h-25,17,7,shadow,255);
                box(cx+sign*16-2,h+1,4,34,paper);
            }
            box(cx-20,h-28,40,33,shadow,12);
            box(cx-17,h-26,34,29,ribbon,11);
            box(cx-12,h-23,22,4,cream,2);
        }
        if(rise>.72f){
            const float f=ease(rise,.72f,1);
            for(int d:{-1,1}){
                const float wave=d==1?pulse(t,3130,3540,4570,4890):0;
                const float dx=wave*(44+9*swing(t,410));
                const float tilt=wave*(12+25*swing(t,410));
                layer(wave>.28f?Image::beans:Image::paw,
                      {240+60.f*d+dx,249-44*f-wave*50,tilt,.89f*f,.89f*f});
            }
        }
        const int baseline=44-motion::round(65*(1-ease(t,1200,2020)));
        if(t<1320){
            text(240,58,"A little something",Font::heading,milk);
            text(240,91,"just for you",Font::title,gold);
        }else{
            text(241,baseline+3,"Merry Christmas!",Font::heading,night);
            text(240,baseline,"Merry Christmas!",Font::heading,gold);
        }
    }
    void welcome(){
        const int step=w.tour,age=w.tourAge();
        if(!step){present(age);return;}
        winterSky(age);box(0,224,480,96,navy);
        image(Image::sill,0,214);
        // Showing the next action alongside an illustration leaves all
        // four tour cards readable without a scroll or a timed advance.
        for(int i=1;i<=4;i++)box(22+(i-1)*32,22,25,7,i==step?gold:dark,3);
        const bool setup=step==4;
        const char *title=step==1?"Hi, I'm Telly!":step==2?"Try a timer":step==3?"Pine Radio":"Local time";
        const char *lines[4];
        if(step==1){
            cub(w.pal.scene,w.pal.age(w.now),99,118,.91f,true);
            hit(A::Willow,0,34,193,202);
            lines[0]="Tap my star for a";lines[1]="little surprise.";
            lines[2]="On the clock, flick";lines[3]="my paw to toss snow.";
        }else if(step==2){
            cub(Story::Listen,age,98,119,.87f,true);
            lines[0]="Tap Timer to set a time.";
            lines[1]=w.voice?"Voice is enabled.":"Voice is optional.";
            lines[2]="Teach me 'Hey Telly'";
            lines[3]="in Voice settings.";
        }else if(step==3){
            box(16,67,164,121,bezel,16);box(18,65,160,118,rgb(0xae5731),16);
            box(26,75,144,66,glass,10);
            cub(Story::Rest,age,64,109,.36f,false,true);
            levels(123,106,72,mint);
            for(int i=0;i<27;i++)box(47+i*4,151,2,i%5?6:12,gold,1);
            box(49+(age/52)%99,149,4,18,coral,2);
            for(int x:{33,162}){box(x-10,149,21,21,bezel,10);box(x-8,149,17,17,cream,8);}
            lines[0]="On Wi-Fi, tap Radio.";
            lines[1]="Swipe to tune. Tap";
            lines[2]="a star to save, or a";
            lines[3]="song to see it larger.";
        }else{
            cub(Story::Rest,age,96,118,.86f,true);
            lines[0]=w.hw.weather.havePlace?w.hw.weather.place:homeCity;
            lines[1]=!w.hw.weather.havePlace||!std::strcmp(lines[0],homeCity)?"Pacific time":"Local time";
            lines[2]=w.hw.online?"Wi-Fi connected.":"Wi-Fi sets the clock";
            lines[3]=w.hw.online?"You're all set!":"and gets weather.";
        }
        box(197,12,273,188,navy,18);
        text(333,52,title,Font::title,gold,true,250);
        for(int i=0;i<4;i++)text(333,87+i*28,lines[i],Font::body,milk,true,252);
        if(setup&&w.wrapped&&w.hw.hasNote){
            button(A::TourBack,12,252,135,56,"Back",dark,milk);
            button(A::Skip,154,252,314,56,"Open my message",gold,navy);
        }else if(setup){
            button(A::Clock,12,252,142,56,"Set time",dark,milk);
            button(A::Network,161,252,142,56,"Wi-Fi",mint,navy);
            button(A::Skip,310,252,158,56,"Home",gold,navy);
        }else{
            button(A::TourBack,12,252,135,56,step==1?"Replay":"Back",dark,milk);
            button(A::Skip,154,252,136,56,"Skip",dark,milk);
            button(A::TourNext,297,252,171,56,"Next",gold,navy);
        }
    }
