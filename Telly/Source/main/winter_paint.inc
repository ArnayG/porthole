// The tiny illustrations reuse the native cub, pines and cabin. All moving
// scenery and the other toys are drawn in RGB565 without a second framebuffer.
    static constexpr Color lagoon=rgb(0x256780),coral=rgb(0xe75b43),ice=rgb(0xa1d7e2);
    void trout(int x,int y,bool bonus=false){
        const Color body=bonus?rgb(0xf4a232):coral;
        for(int dx=0;dx<13;dx++){
            int dy=12-dx*2/3;
            box(x-30+dx,y-dy,1,dy*2+1,navy);
            if(dx>2)box(x-30+dx,y-dy+2,1,dy*2-3,body);
        }
        box(x-11,y-19,16,13,navy,5);box(x-9,y-17,12,10,body,4);
        box(x-20,y-15,48,31,navy,15);box(x-17,y-12,42,25,body,12);
        box(x-12,y+5,32,7,bonus?milk:orange,4);
        box(x-13,y-5,8,7,milk,4);box(x-7,y-9,7,15,milk,3);
        box(x+7,y-10,14,14,milk,7);box(x+12,y-7,7,8,night,3);box(x+15,y-6,2,2,milk);
        for(int i=0;i<5;i++)box(x+17+i,y+5-i/2,2,2,navy);
    }
    void glacier(int x,int y,int wide,int n){
        const Color shade[]={rgb(0x47749a),rgb(0x408797),rgb(0x636c9b)};
        const Color fill[]={rgb(0x91d3ef),rgb(0x80dbdb),rgb(0xb3caf2)};
        box(x,y+4,wide,19,night,6);
        box(x,y+1,wide,19,shade[n%3],5);box(x,y,wide,16,fill[n%3],5);
        box(x,y,wide,7,milk,3);
        for(int j=7;j+7<wide;j+=33)box(x+j,y+4,5,4+(j+n*7)%7,milk,2);
    }
    void gamesMenu(){
        box(0,0,width,height,paper);head("Games");
        button(A::Radio,372,8,99,45,"Radio",gold,navy,Font::label);
        static const char *const titles[]={"Star flight","Snow pairs","Cabin lights","Ice fishing","Snow stack","Ice trail"};
        const Color bg[]={ice,mint,dark,rgb(0xffd399),rgb(0x46466d),rgb(0xabbfe5)};
        const A game[]={A::Flight,A::Pairs,A::Lights,A::Fishing,A::Stack,A::Trail};
        for(int i=0;i<6;i++){
            const int x=i<3?11:245,y=64+83*(i%3);
            box(x,y+3,224,74,rgb(0xdccbaf),15);box(x,y,224,74,bg[i],15);
            int a=x+40,b=y+36;
            switch(i){
            case 0:layer(Image(int(Image::fly0)+int((w.now/375)%4)),{float(a),float(b),0,.76f,.76f});break;
            case 1:
                box(x+14,y+8,36,47,pine,7);box(x+19,y+13,26,37,mint,5);
                box(x+28,y+19,38,46,milk,7);
                layer(Image::tileMitten,{float(x+47),float(y+42),0,.79f,.79f});break;
            case 2:image(Image::tileHome,x+13,y+10);box(x+60,y+13,4,4,gold);break;
            case 3:trout(a,b+int(w.now/500%2)*2);break;
            case 4:glacier(x+12,y+39,56,1);glacier(x+20,y+20,46,2);break;
            default:
                layer(Image::tileFir,{float(a-10),float(b-4),0,.99f,.99f});
                box(x+18,y+50,47,6,milk,3);
                cub(Story::Rest,0,a+10,b+1,.245f,false,true);break;
            }
            text(x+146,y+43,titles[i],Font::body,i==2||i==4?milk:navy,true,145);
            hit(game[i],x,y,224,74);
        }
    }
    void scoreLine(const char *name,const char *scoreText){
        box(0,0,width,57,navy);
        button(A::Back,8,5,79,45,"Games",dark,milk,Font::label);
        text(179,35,name,Font::body,milk,true,161);
        text(324,35,scoreText,Font::body,gold,true,108);
        button(A::GamePause,386,5,86,45,"Pause",gold,navy,Font::label);
    }
    void fishLake(){
        auto &g=w.game;
        int t=g.elapsed;
        image(Image::day,0,0);
        box(0,132,width,188,ice);box(0,127,width,12,milk);
        for(int j=0;j<26;j++){
            int x=(j*79+42)%480,y=146+(91*j)%168;
            box(x,y,16+7*(j%4),3,j%2?blue:rgb(0x84bfce),1);
        }
        for(int j=0;j<7;j++)layer(Image::tileFir,{float(21+74*j),114,0,.93f,.93f});
        box(9,194,136,51,milk,24);box(23,211,104,13,ice,6);
        const bool hitFish=g.effectUntil>t&&g.latest>0;
        cub(hitFish?Story::Win:Story::Rest,hitFish?650+t-g.effectUntil:0,78,154,.62f);
        char score[32];std::snprintf(score,sizeof score,"%d fish",g.score);
        box(11,244,133,51,navy,20);text(77,277,score,Font::title,gold,true,124);
        for(int k=0;k<4;k++){
            const int x=231+157*(k%2),y=157+119*(k/2);
            bool up=g.stage==Stage::Play&&(k==g.fish||k==g.mitten);
            box(x-69,y-23,138,55,rgb(0x71adbf),26);
            box(x-69,y-27,138,52,milk,25);
            box(x-60,y-21,120,40,navy,20);box(x-56,y-14,112,32,lagoon,16);
            box(x-41,y+3,23,3,ice,1);box(x+27,y-3,13,3,ice,1);
            if(up){
                const int rise=clamp((t-g.surface)*32/125,0,32);
                int cy=y+3-rise+int(3*sinf(float(t%800)*.007854f));
                if(k==g.mitten)image(Image::tileMitten,x-26,cy-26);
                else trout(x,cy,g.streak%4==3);
                for(int i=0;i<4;i++)box(x+(i&1?1:-1)*(29+i*6),y-8-(t/19+i*7)%19,5,7,milk,2);
            }else if(g.effectUntil>t&&g.hitIce==k){
                int cy=y-31+(g.effectUntil-t)/16;
                box(x-25,cy-20,50,34,g.latest>0?pine:rust,13);
                text(x,cy+5,g.latest<0?"-1":g.latest==2?"+2":"+1",Font::body,milk);
            }
            box(x-43,y+12,81,4,ice,2);
            hit(A(int(A::Cell)+k),x-74,y-75,148,112);
        }
        std::snprintf(score,sizeof score,"%d s",max(0,(Arcade::length-t+999)/1000));
        scoreLine("Ice fishing",score);
        box(0,53,width*max(0,Arcade::length-t)/Arcade::length,4,coral);
    }
    void snowStack(){
        auto &g=w.game;
        nightSky();
        box(0,282,width,38,lagoon);box(0,280,width,5,ice);
        for(int i=0;i<6;i++)layer(Image::tileFir,{float(17+i*89),272,0,1.2f,1.2f});
        const int scroll=max(0,g.score-4);
        int top=267-(g.score-scroll)*21;
        for(int i=max(0,scroll-2);i<=g.score;i++){
            auto b=g.shelves[i];glacier(b.x,267-(i-scroll)*21,b.width,i);
        }
        auto base=g.shelves[g.score];
        if(g.stage==Stage::Play){
            int x=g.blockX(),y=131;
            for(int j=y+27;j<top-2;j+=9){
                box(base.x,j,2,4,gold);box(base.x+base.width-2,j,2,4,gold);
            }
            cub(Story::Rest,0,x+base.width/2,y-34,.30f);
            glacier(x,y,base.width,g.score+1);
        }
        if(g.effectUntil>g.elapsed && g.score){
            int t=415-(g.effectUntil-g.elapsed);
            if(g.offcut){
                int edge=g.slideSide>0?base.x+base.width:base.x-g.offcut;
                glacier(edge+g.slideSide*t/12,top+t*t/1300,g.offcut,g.score);
            }else{
                for(int s:{-1,1})layer(Image::spark,{float(240+s*(105+t/9)),float(top-t/11),float(t/4),.38f,.38f});
            }
        }
        box(108,282,264,33,navy,13);
        text(240,305,g.latest==1&&g.effectUntil>g.elapsed?"Perfect!":"Tap to drop",Font::body,gold);
        char label[20];std::snprintf(label,sizeof label,"%d / %d",g.score,Arcade::summit);
        scoreLine("Snow stack",label);
        hit(A::Cell,0,58,width,height-58);
    }
    void arrow(int x,int y,int dir,Color c){
        int dx=(dir==1)-(dir==3),dy=(dir==2)-(dir==0);
        for(int t=-12;t<=11;t++)box(x+dx*t-2,y+dy*t-2,5,5,c,1);
        for(int t=0;t<12;t++)for(int s:{-1,1})
            box(x+dx*(13-t)+s*dy*t-2,y+dy*(13-t)+s*dx*t-2,5,5,c,1);
    }
    void iceTrail(){
        auto &g=w.game;auto &map=g.lake();
        box(0,0,480,320,blue);box(9,58,252,252,lagoon,14);
        for(int k=0;k<25;k++){
            int x=37+k%5*49,y=86+k/5*49;
            bool tree=(map.trees>>k)&1u;
            box(x-23,y-23,47,47,tree?mint:k%2?rgb(0xc6ebf4):rgb(0xbbdeeb),7);
            if(tree)layer(Image::tileFir,{float(x),float(y),0,.88f,.88f});
            else if(k==map.cabin){
                box(x-23,y-23,47,47,gold,8);layer(Image::tileHome,{float(x),float(y),0,.89f,.89f});
            }else{
                box(x-15,y-13,12,3,milk,1);box(x-12,y-8,17,2,milk,1);
            }
            if(!tree){
                int dx=k%5-g.bear%5,dy=k/5-g.bear/5;
                if((dx==0)!=(dy==0)){
                    int dir=dx>0?1:dx<0?3:dy>0?2:0;
                    hit(A(int(A::Cell)+dir+4),x-23,y-23,47,47);
                }
            }
        }
        int progress=clamp(230+g.elapsed-g.sliding,0,230);
        int q=230-(230-progress)*(230-progress)/230;
        int bx=37+(g.oldBear%5*(230-q)+g.bear%5*q)*49/230;
        int by=86+(g.oldBear/5*(230-q)+g.bear/5*q)*49/230;
        cub(Story::Rest,0,bx,by,.24f,false,true);
        button(A::Back,9,6,78,45,"Games",pine,milk,Font::label);
        char title[42];std::snprintf(title,sizeof title,"Ice trail    %d / %d",g.round,Arcade::levels);
        text(238,37,title,Font::title,navy,true,249);
        button(A::GameReset,381,6,89,45,"Reset",pine,milk,Font::label);
        std::snprintf(title,sizeof title,"%d moves   Par %d",g.steps,map.par);
        text(370,81,title,Font::label,pine,true,198);
        for(int i=0;i<4;i++){
            int x=370+64*((i==1)-(i==3)),y=178+58*((i==2)-(i==0));
            const bool hint=i==g.hint,ok=g.glide(g.bear,i)!=g.bear;
            box(x-29,y-26,58,54,ok?navy:rgb(0xacccc7),15);
            box(x-29,y-27,58,51,hint?gold:ok?leaf:mint,15);
            arrow(x,y-2,i,hint?navy:ok?milk:rgb(0x689292));
            hit(A(int(A::Cell)+i),x-29,y-27,58,54);
        }
        layer(Image::tileIce,{370,178,0,.68f,.68f});
        button(A::GameHint,278,270,184,45,"Hint",gold,navy,Font::label);
    }
