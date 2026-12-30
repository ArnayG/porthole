// Members of Canvas. All hit boxes use native 480 by 320 coordinates.
    #include "winter_paint.inc"
    const char *gameTitle(){
        static const char *const gameNames[]={"Star flight","Snow pairs","Cabin lights","Ice fishing","Snow stack","Ice trail"};
        return gameNames[int(w.game.kind)];
    }
    void nightSky(){
        box(0,0,480,320,night);
        for(int n=0;n<49;++n){
            int x=(n*83+23)%480,y=55+(n*129+7)%259;
            dot(x,y,milk,170);
            if(n%4==0){box(x-2,y,5,1,gold);box(x,y-2,1,5,gold);}
        }
    }
    void gameSummary(){
        auto &g=w.game;
        bool pause=g.stage==Stage::Pause,end=g.stage==Stage::End;
        nightSky();
        button(A::Back,9,8,76,45,"Games",dark,milk,Font::label);
        text(240,38,gameTitle(),Font::title,milk);
        box(13,65,454,170,paper,20);
        const char *title="Follow the stars";
        const char *first="Tap or drag to steer.";
        const char *second="Dodge storm clouds.";
        char main[40]{},sub[42]{},note[42]{};
        if(g.kind==Game::Pairs){
            title="Find six pairs";
            first="Tap two cards to flip.";
            second="Match all the pictures.";
        }else if(g.kind==Game::Lights){
            title="Light all nine";
            first="Tap a window to flip it";
            second="and adjacent windows.";
        }else if(g.kind==Game::Fishing){
            title="Catch lunch";
            first="Tap fish as they pop up.";
            second="Leave the mittens alone.";
        }else if(g.kind==Game::Stack){
            title="Up to the stars";
            first="Tap to stack the ice.";
            second="Line up all 20 blocks.";
        }else if(g.kind==Game::Trail){
            title="Skate home";
            first="Slide until a tree or edge";
            second="stops you. Find the cabin!";
        }
        if(pause){title="Paused";first="Take your time.";second="Telly can wait.";}
        if(end){
            if(g.kind==Game::Flight){
                std::snprintf(main,sizeof main,"%d %s",g.score,g.score==1?"star":"stars");
                std::snprintf(sub,sizeof sub,"Best flight   %d",g.bestFlight);
                first=sub;second=g.score?"A bright trip home!":"Try flying a bit higher.";
            }else if(g.kind==Game::Pairs){
                std::snprintf(main,sizeof main,"All six pairs!");
                std::snprintf(sub,sizeof sub,"%d turns this round",g.steps);
                std::snprintf(note,sizeof note,"Best round   %d",g.fewest);
                first=sub;second=note;
            }else if(g.kind==Game::Fishing){
                std::snprintf(main,sizeof main,"%d fish",g.score);
                std::snprintf(sub,sizeof sub,"Best catch   %d",g.bestFish);
                first=sub;second=g.score?"Lunch for the whole den!":"Watch for orange fins.";
            }else if(g.kind==Game::Stack){
                std::snprintf(main,sizeof main,"%s",g.score==Arcade::summit?"At the top!":"Soft landing!");
                std::snprintf(sub,sizeof sub,"%d blocks    Best %d",g.score,g.bestStack);
                std::snprintf(note,sizeof note,"%d perfect drops",g.cleanDrops);
                first=sub;second=note;
            }else if(g.kind==Game::Trail){
                std::snprintf(main,sizeof main,"%s",g.round==Arcade::levels?"All trails clear!":"Home at last");
                std::snprintf(sub,sizeof sub,"Trail %d of %d",g.round,Arcade::levels);
                std::snprintf(note,sizeof note,"%d moves    Par %d",g.steps,g.lake().par);
                first=sub;second=note;
            }else{
                std::snprintf(main,sizeof main,"%s",g.round==8?"All eight lit!":"Lights on!");
                std::snprintf(sub,sizeof sub,"Cabin %d of 8",g.round);
                std::snprintf(note,sizeof note,"%d %s",g.steps,g.steps==1?"move":"moves");
                first=sub;second=note;
            }
            title=main;
        }
        if(end) cub(Story::Win,int(w.now%2670),86,136,.54f);
        else if(pause) cub(Story::Bed,0,82,132,.54f);
        else if(g.kind==Game::Flight){
            image(Image::glint,84,91);image(Image::fly0,36,124);
            for(int j=0;j<4;j++)box(22+6*j,142+j*3,10,2,leaf);
        }else if(g.kind==Game::Pairs){
            box(33,107,58,68,leaf,9);image(Image::tileStar,36,114);
            box(73,134,58,68,mint,9);image(Image::tileStar,77,143);
        }else if(g.kind==Game::Fishing){
            box(29,154,110,31,ice,15);trout(88,129);box(39,132,8,9,lagoon,4);
        }else if(g.kind==Game::Stack){
            for(int i=0;i<3;i++)glacier(38+i*5,163-i*22,95-i*9,i);
            layer(Image::glint,{86,99,0,.7f,.7f});
        }else{
            image(Image::tileHome,52,120);
            image(Image::glint,90,96);
        }
        text(302,122,title,Font::heading,rust,true,301);
        text(302,164,first,Font::body,navy,true,302);
        text(302,193,second,Font::body,navy,true,302);
        const bool next=end && ((g.kind==Game::Lights && g.round<8)||
            (g.kind==Game::Trail&&g.round<Arcade::levels));
        button(pause?A::GameResume:next?A::GameNext:A::GameStart,13,249,454,58,
               pause?"Resume":next?(g.kind==Game::Trail?"Next trail":"Next cabin"):end?"Play again":g.kind==Game::Flight?"Fly for 30 seconds":g.kind==Game::Fishing?"Fish for 30 seconds":"Play",
               gold,navy,Font::title);
    }
    void flight(){
        auto &g=w.game;
        const int t=g.elapsed;
        image(Image::day,0,0);
        // Trees pass in the foreground while distant snow moves slowly.
        for(int i=0;i<18;++i){
            int x=480-((i*137+t/(24+(i%5)*7))%490),y=64+((i*79+t/(54+i*3))%225);
            box(x,y,3,3,milk,1);
        }
        for(int i=0;i<6;++i){
            int x=480-((t/7+i*98)%588);
            image(Image::tileFir,x,289+i%3*5);
        }
        for(auto &o:g.objects)if(o.live){
            int x=o.x(t);
            if(o.storm)image(Image::storm,x-30,o.y-24);
            else image(Image::glint,x-19,o.y-19);
        }
        const int y=int(g.altitude);
        for(int i=0;i<3;i++)box(13+i*8,y-4+7*i,14,2,milk);
        int wing=int(t/103)%6;
        image(Image(int(Image::fly0)+(wing>=4?6-wing:wing)),49,y-30);
        if(g.effectUntil>t && g.latest){
            int sy=y>120?y-44:y+33;
            box(108,sy-19,46,27,g.latest>0?pine:rust,12);
            text(131,sy+1,g.latest>0?"+1":"-1",Font::label,milk);
        }
        box(0,0,width,55,navy);
        button(A::Back,8,5,79,45,"Games",dark,milk,Font::label);
        button(A::GamePause,386,5,86,45,"Pause",gold,navy,Font::label);
        image(Image::glint,129,8);
        char a[24]{};
        std::snprintf(a,sizeof a,"%d",g.score);
        text(194,37,a,Font::title,milk);
        std::snprintf(a,sizeof a,"%d s",max(0,(Arcade::length-t+999)/1000));
        text(307,37,a,Font::title,milk);
        box(0,54,width,5,dark);box(0,54,480*max(0,Arcade::length-t)/Arcade::length,5,gold);
        hit(A::Steer,0,60,width,260);
    }
    void pairs(){
        auto &g=w.game;
        box(0,0,width,height,blue);
        button(A::Back,9,8,79,45,"Games",pine,milk,Font::label);
        char title[40]{};
        std::snprintf(title,sizeof title,"%d of 6 pairs",g.score);
        text(223,39,title,Font::title,navy);
        std::snprintf(title,sizeof title,"%d turns",g.steps);
        text(409,37,title,Font::label,pine,true,126);
        constexpr Color surround=rgb(0x45857d);
        for(int i=0;i<12;i++){
            int x=12+i%4*116,y=62+i/4*84;
            const bool matched=(g.matched>>i)&1;
            const bool up=matched || i==g.first || i==g.second;
            box(x,y+3,108,75,up?rgb(0xa5bab2):pine,13);
            box(x,y,108,75,up?(matched?mint:paper):leaf,13);
            if(up){
                image(Image(int(Image::tileStar)+g.cards[i]),x+28,y+12);
                if(matched){
                    box(x+83,y+6,19,19,pine,9);
                    for(int j=0;j<5;j++)box(x+86+j,y+14+j,3,3,milk);
                    for(int j=0;j<7;j++)box(x+90+j,y+18-j,3,3,milk);
                }
            }else{
                box(x+5,y+5,98,65,surround,10);box(x+7,y+7,94,61,pine,9);
                for(int j=-12;j<=12;++j){int dx=12-(j<0?-j:j);box(x+54-dx,y+37+j,2*dx+1,1,gold);}
                box(x+30,y+36,5,4,mint,2);box(x+74,y+36,5,4,mint,2);
                box(x+53,y+23,3,29,gold);box(x+40,y+36,29,3,gold);
            }
            hit(A(int(A::Cell)+i),x,y,108,76);
        }
    }
    void lights(){
        auto &g=w.game;
        nightSky();
        button(A::Back,9,7,77,45,"Games",dark,milk,Font::label);
        text(238,37,"Cabin lights",Font::title,milk);
        char t[31]{};std::snprintf(t,sizeof t,"%d / 8",g.round);
        text(423,36,t,Font::body,gold);
        box(24,101,214,207,rgb(0xa94d36),7);
        for(int i=0;i<9;i++)box(24,106+23*i,214,3,rgb(0x753a32));
        image(Image::roof,15,56);
        for(int i=0;i<9;i++){
            int x=34+66*(i%3),y=114+63*(i/3);
            bool on=g.lit&(1<<i);
            box(x-2,y-2,62,59,g.hint==i?milk:navy,7);
            box(x+2,y+2,54,51,on?gold:dark,5);
            box(x+6,y+6,46,43,on?rgb(0xffedaa):night,3);
            Color bar=on?rgb(0xde883e):rgb(0x52697c);
            box(x+26,y+2,5,51,bar);box(x+2,y+25,54,5,bar);
            if(g.hint==i){box(x+13,y+12,32,32,rust,16);text(x+29,y+36,"!",Font::body,milk);}
            hit(A(int(A::Cell)+i),x-2,y-2,62,59);
        }
        box(19,300,223,9,milk,4);
        text(362,97,"Light all nine",Font::title,gold,true,207);
        std::snprintf(t,sizeof t,"%d %s",g.steps,g.steps==1?"move":"moves");
        text(362,133,t,Font::body,milk);
        button(A::GameHint,263,162,202,61,g.hint<0?"Hint":"Tap the !",gold,navy);
        button(A::GameReset,263,242,202,61,"Start over",dark,milk);
    }
    void gameScreen(){
        auto &g=w.game;
        if(g.stage==Stage::Ready || g.stage==Stage::Pause || g.stage==Stage::End)gameSummary();
        else if(g.kind==Game::Flight)flight();
        else if(g.kind==Game::Pairs)pairs();
        else if(g.kind==Game::Fishing)fishLake();
        else if(g.kind==Game::Stack)snowStack();
        else if(g.kind==Game::Trail)iceTrail();
        else lights();
    }
