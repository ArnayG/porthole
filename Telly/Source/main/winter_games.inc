// Included inside Arcade. Only fixed-size state is needed on the TV.
// Ice trail. A move goes to the next tree, edge or cabin. Each map was
// checked from every free tile so a detour can never strand Telly.
    struct Lake {uint32_t trees;int origin,cabin,par;};
    static constexpr Lake lakes[]={
        {0x0203815u,22,15,2},
        {0x0430190u,19,10,3},
        {0x0010882u,8,5,3},
        {0x0091848u,4,7,4},
        {0x0484480u,0,13,4},
        {0x0803100u,7,18,5},
        {0x0020380u,2,13,5},
        {0x0811024u,0,17,6},
        {0x0403902u,10,7,7},
        {0x0380043u,24,8,8},
        {0x0920a06u,4,16,9},
        {0x000e204u,20,3,10}
    };
    static constexpr int levels=int(sizeof lakes/sizeof lakes[0]);
    int bear=0,oldBear=0,sliding=0;
    const Lake &lake()const{return lakes[round-1];}
    int glide(int from,int dir)const{
        static constexpr int d[]={-5,1,5,-1};
        if(dir<0||dir>3)return from;
        while(from!=lake().cabin){
            int to=from+d[dir];
            if(to<0||to>=25||(dir==1&&from%5==4)||(dir==3&&from%5==0)||
                ((lake().trees>>to)&1))break;
            from=to;
        }
        return from;
    }
    // Breadth-first hint, including after a wrong turn.
    int route()const{
        if(bear==lake().cabin)return -1;
        int8_t queue[25]{},firstDir[25]{};
        int count=1;
        uint32_t seen=1u<<bear;queue[0]=int8_t(bear);
        for(int k=0;k<count;k++){
            for(int dir=0;dir<4;dir++){
                const int next=glide(queue[k],dir);
                if(seen&(1u<<next))continue;
                seen|=1u<<next;
                int firstMove=k?firstDir[k]:dir;
                if(next==lake().cabin)return firstMove;
                firstDir[count]=int8_t(firstMove);queue[count++]=int8_t(next);
            }
        }
        return -1;
    }
    void resetTrail(){
        bear=oldBear=lake().origin;sliding=steps=elapsed=0;hint=-1;
    }
    void slide(int dir){
        if(sliding>elapsed)return;
        int next=glide(bear,dir);
        if(next==bear)return;
        oldBear=bear;bear=next;hint=-1;steps++;sliding=elapsed+230;
        if(bear==lake().cabin)finish();
    }
    // Ice fishing. The catch window excludes the short splash between turns.
    int fish=-1,mitten=-1,dive=0,surface=0,hitIce=-1,streak=0,bestFish=0;
    void surfaceFish(){
        int previous=fish;
        do fish=int(choose(4));while(previous==fish);
        mitten=elapsed<2800?-1:(fish+1+int(choose(3)))%4;
        surface=elapsed;dive=elapsed+1400-elapsed/49;
    }
    void catchFish(int hole){
        if(hole<0||hole>3||fish<0||elapsed<surface+60||elapsed>=dive)return;
        if(hole!=fish&&hole!=mitten)return;
        if(hole==fish){
            ++streak;latest=streak%4?1:2;score+=latest;
        }else{
            streak=0;latest=-1;if(score>0)--score;
        }
        ++steps;hitIce=hole;fish=mitten=-1;
        effectUntil=elapsed+425;dive=elapsed+450;
    }
    // Snow stack. The next shelf is the exact overlap of two ice blocks.
    // Perfect drops have a small snap margin for a small LCD's refresh rate.
    struct Shelf {int x,width;};
    static constexpr int summit=20;
    Shelf shelves[summit+1]{};
    int placedAt=0,offcut=0,slideSide=0,bestStack=0,cleanDrops=0;
    int blockX()const{
        const int span=460-shelves[score].width;
        const int t=elapsed-placedAt;
        const int offset=((t>0?t:0)*(185+score*10)/1000)%(2*span);
        const int u=offset>span?span*2-offset:offset;
        return 10+((score&1)?span-u:u);
    }
    void dropBlock(){
        if(score>=summit||elapsed<placedAt+95)return;
        auto top=shelves[score];const int x=blockX(),diff=x-top.x;
        int loss=diff<0?-diff:diff;
        if(loss<=10){loss=0;++cleanDrops;}
        if(top.width-loss<10){latest=-1;finish();return;}
        latest=loss?0:1;
        slideSide=diff>0?1:-1;offcut=loss;
        shelves[++score]={top.x+(slideSide>0?loss:0),top.width-loss};
        placedAt=elapsed+190;effectUntil=elapsed+415;
        if(score==summit)finish();
    }
    bool moving()const{
        return stage==Stage::Reward || (stage==Stage::Play &&
            (kind==Game::Flight||kind==Game::Fishing||kind==Game::Stack||
              (kind==Game::Trail&&sliding!=0)));
    }
