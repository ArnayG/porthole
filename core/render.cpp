#include "paint.hpp"
namespace port {
using namespace pictures;

namespace {
int scaled(int n,int scale){return (n*scale+128)>>8;}
void companion(const World &w,Canvas c,int x,int y,int scale,bool happy=false){
    unsigned t=w.clock;
    const bool idle=w.view==View::Window&&!w.still;
    if(!w.sky()) {
        c.blit(Sphere,x,y,scale);
        int pose=Rocky0+(t/135)%16;
        int hello=int(w.trip%17100)-6900;
        if(idle&&hello>=0&&hello<1750)pose=Wave0+hello/175;
        if(happy) pose=Wave0+clamp((1910-w.gesture)/191,0,9);
        int lean=idle?wave(t,6450)/10+wave(t,3100)/32:0;
        c.turn(pose,x+scaled(wave(t,4350)/37,scale),y+scaled(-4+wave(t,3100)/32,scale),scale,lean);
        c.blit(Glass,x,y,scale);
    } else {
        const int bank=idle?w.bank:0;
        c.turn(happy || (!w.still && (t%4300)<165)?Blink:Ace,x,y,scale,bank);
        c.turn(Scarf0+(t/79)%10,x,y,scale,bank,-79,-33);
        c.turn(Prop0+(t/32)%10,x,y,scale,bank,82,25);
        const int lift=happy?min(18,max(0,min(w.gesture,1910-w.gesture))/17):
                         (idle?max(0,wave(t+1700,3300)/21):0);
        c.turn(Woodstock,x,y,scale,bank,-81+lift/4,-69-lift+wave(t,1440)/88);
    }
}
void burst(const World &w,Canvas c) {
    if(!w.flash)return;
    const int radius=8+(500-w.flash)/8;
    for(int i=0;i<8;i++) {
        int px=w.flashX+radius*wave(i*100,800)/256;
        int py=w.flashY+radius*wave(i*100+200,800)/256;
        c.blit(i%3==0?Heart:Star,px,py,w.flash/4+18);
    }
}
void skyMotion(const World &w,Canvas c) {
    if(w.sky()){
        // Several depths of scenery pass at different speeds. The balloon
        // and the low cloud stay within reach for the field guide.
        auto drift=[&](int start,int y,int size,int speed){
            int x=560-int(((560-start)+w.clock/speed)%640);
            c.blit(Cloud,x,y,size);
        };
        drift(54,46,236,36);drift(204,23,151,46);
        drift(452,116,208,27);drift(310,92,162,37);drift(97,128,148,28);
        const auto cloud=w.landmark(3),balloon=w.landmark(0);
        c.blit(Cloud,cloud.x,cloud.y-10,266);
        c.turn(Balloon,balloon.x,balloon.y,203,15+wave(w.clock,8800)/16);
        int loop=int(w.trip%20400)-8600;
        if(!w.still && loop>0 && loop<4520){
            for(int i=0;i<32;i++){
                int age=loop-i*100,angle=i*32;
                if(age<300||age>=1400)continue;
                int x=240+(sine(angle)*62/16384)-age/55;
                int y=127+sine(256+angle)*49/16384;
                c.circle(x,y,(1400-age)/400,white);
            }
        }
        if(w.still)return;
        for(int i=0;i<4;i++) {
            int x=540-int((w.clock/(30+i*6)+i*157)%600);
            int y=37+i*47;
            if(x>30 && x<450)c.stroke(x,y,x+13+i,y,0,white);
        }
        return;
    }
    for(int i=0;i<32;i++){
        int x=30+i*137%420,y=36+(i*i*47+61)%193;
        if(wave(w.clock+i*711,2350+i*54)>177){
            c.rect(x-2,y,5,1,white);c.rect(x,y-2,1,5,white);
        }
    }
    int phase=w.clock%10300;
    if(phase>=3400 && phase<4300){
        int x=440-(phase-3400)*4/9,y=39+(phase-3400)/6;
        int len=min(40,min((phase-3400)/4,(4300-phase)/4));
        c.stroke(x,y,min(x+len,452),y-len*3/8,0,white);c.circle(x,y,2,gold);
    }
    const auto ring=w.landmark(0),moon=w.landmark(1),earth=w.landmark(2),star=w.landmark(3);
    c.turn(Saturn,ring.x,ring.y,256,-11+wave(w.clock,16960)/13);
    c.turn(Moon,moon.x,moon.y,251,40+wave(w.clock,21860)/9);
    c.turn(Earth,earth.x+8,earth.y+23,305,37+wave(w.clock,29600)/6);
    c.turn(Spark,star.x,star.y,266+wave(w.clock,2830)/9,26);
}
void window(const World &w,Canvas c) {
    c.backdrop(w.sky()?Sky:Orbit);
    skyMotion(w,c);
    companion(w,c,w.center.x,w.center.y,w.scale,w.gesture>0);
    c.trim(w.sky());
    if(w.gesture>0) {
        static constexpr const char* rocky[]={"Knock knock!","Good catch!","Your turn!","Hello, Earth!","Zero G!","One more?"};
        static constexpr const char* snoopy[]={"Chocks away!","Good boy!","Fly with me!","Up we go!","Tailwind!","Air mail!"};
        const char *line=w.sky()?snoopy[w.quip]:rocky[w.quip];
        int x=117,y=46,b=c.length(Pen,line)+26;
        c.stroke(x+30,y+8,x+55,y+30,5,ink);
        c.stroke(x+30,y+8,x+55,y+30,3,white);
        c.pill(x-b/2,y-19,b,40,ink,15);
        c.pill(x-b/2+2,y-17,b-4,36,white,13);c.center(Pen,x,y+8,line);
    } else if(w.hint) {
        const char *s=w.sky()?"Try the balloon or the sun.":"Try a planet or the moon.";
        c.pill(109,207,262,30,ink);c.center(Text,240,228,s,white);
    }
    if(w.hw.live!=Route::Local) {
        c.pill(174,23,132,25,ink);
        if(w.hw.live==Route::Bluetooth&&w.hw.passkey[0]){
            c.glyph(Small,189,40,"Pair",white);c.glyph(Text,226,41,w.hw.passkey,gold);
        }else{
            c.glyph(Small,185,40,w.hw.live==Route::USB?"USB audio":"Bluetooth",white);
            for(int i=0;i<5;i++){
                int h=2+((clamp(w.hw.level,0,100)*(i*43%13+4))/100);
                c.rect(266+i*6,35-h/2,4,h,w.hw.playing?mint:blue);
            }
        }
    }
    if(w.down && w.sy>=251) {
        int x=w.sx<60?30:w.sx<166?111:w.sx<293?229:w.sx<421?355:450;
        c.circle(x,311,4,white);
    }
    burst(w,c);
}

struct Entry {
    int image;
    int scale;
    const char *name,*line1,*line2,*line3,*hint,*aside;
};
constexpr Entry entries[]={
    {Saturn,209,"Saturn","The rings are billions","of icy bits and rocks,","each in its own orbit.","Find the planet with rings.","A snowstorm going in circles!"},
    {Moon,374,"The Moon","The Moon spins once","per orbit. The same side","always faces Earth.","Tap the little gray world.","I wonder what's on the far side."},
    {Earth,175,"Earth","Water covers about","71 percent of Earth's","surface.","Tap the blue planet below.","That's a lot of swimming."},
    {Spark,385,"Starlight","Light from the Sun","takes about 8 minutes","to reach Earth.","Find the big gold sparkle.","A very fast postcard."},
    {Balloon,266,"Hot air balloon","Warm air is less dense","than cool air. That helps","a hot air balloon rise.","Look for the striped balloon.","A picnic basket in the sky!"},
    {Sun,283,"The Sun","The Sun is a star. Its","light takes about eight","minutes to get here.","Find the sun in the east.","Just the spot for a nap."},
    {Mountain,193,"High peaks","Mountains push air up.","Rising air cools, and","clouds can form.","Find the tall snowy peak.","Mind the wingtips!"},
    {Cloud,221,"Cumulus","These puffy clouds","often have flat bases","and rounded tops.","Tap a fluffy cloud on the left.","That one looks like a biscuit."}
};
const char *gameTitle(const World &w,int i) {
    static constexpr const char* names[]={"Star scoop","Echo chamber","Orbit hoops",
                                          "Air mail","Signal school","Sky hoops"};
    return names[i+(w.sky()?3:0)];
}
int gameIcon(const World &w,int i) {
    if(i==0)return w.sky()?Letter:Star;
    return i==1?Bolt:Hoop;
}
void page(Canvas c,const char *heading){
    c.fade();c.blit(Sheet,240,160);
    c.glyph(Title,72,61,heading);
    c.stroke(70,69,389,68,1,teal);
    c.circle(415,46,19,ink);c.circle(415,45,16,pink);
    c.stroke(409,39,421,51,1,ink);c.stroke(421,39,409,51,1,ink);
}
void notePage(const World &w,Canvas c){
    const auto &f=entries[w.note+4*w.sky()];
    page(c,f.name);
    c.pill(68,88,119,111,ink,13);c.pill(71,91,113,105,w.sky()?rgb(0x9adbee):blue,11);
    c.blit(f.image,128,144,f.scale);
    c.glyph(Text,202,116,f.line1);c.glyph(Text,202,141,f.line2);c.glyph(Text,202,166,f.line3);
    c.center(Pen,247,218,f.aside,teal);
    c.button(71,231,145,"My log",mint);c.button(233,231,188,"Back to view",gold);
}
void logPage(const World &w,Canvas c){
    page(c,w.sky()?"Pilot's log":"Ship's log");
    int total=0;
    for(int i=0;i<4;i++) {
        int x=67+(i%2)*188,y=82+(i/2)*79;
        bool found=w.book().found&(1u<<i);
        const Entry &e=entries[i+4*w.sky()];
        total+=found;
        c.pill(x,y+2,177,68,ink);
        c.pill(x+2,y+2,173,64,found?mint:rgb(0xffe9b9),8);
        c.circle(x+31,y+34,25,found?blue:rgb(0xd6a166));
        if(found)c.blit(e.image,x+31,y+34,e.scale*37/100);
        else c.center(Title,x+31,y+44,"?",paper);
        if(found && c.length(Text,e.name)>114)c.glyph(Small,x+60,y+39,e.name);
        else c.glyph(Text,x+60,y+39,found?e.name:"Clue");
    }
    c.glyph(Pen,326,58,Number(total));c.glyph(Pen,345,58,"/ 4");
    c.center(Text,249,264,w.hint?entries[w.note+4*w.sky()].hint:
             total==4?"All four found! Tap an entry to reread it.":"Tap a clue, then find it in the view.",teal);
}
void gamesPage(const World &w,Canvas c){
    page(c,w.sky()?"Flight school":"Zero-G games");
    for(int i=0;i<3;i++){
        const int y=81+63*i;
        c.pill(66,y+2,363,54,ink);
        c.pill(68,y+2,359,50,i==0?gold:i==1?mint:rgb(0xffaf80),8);
        c.blit(gameIcon(w,i),98,y+27,i==2?160:239);
        c.glyph(Pen,127,y+34,gameTitle(w,i));
        if(w.book().medals&(1u<<i))c.blit(Medal,344,y+24,148);
        else {c.glyph(Small,300,y+32,"Best");c.glyph(Text,339,y+33,Number(w.book().best[i]));}
        c.stroke(393,y+18,402,y+27,1,ink);c.stroke(402,y+27,393,y+36,1,ink);
    }
}
void gameSheet(const World &w,Canvas c){
    const int g=int(w.game);
    if(w.view==View::Brief) {
        page(c,gameTitle(w,g));
        companion(w,c,249,125,109);
        const char *line1,*line2;
        if(g==0) {
            line1="Drag up or down to steer for 35 seconds.";
            line2=w.sky()?"Catch 12 letters. Dodge storm clouds.":"Catch 12 stars. Dodge the rocks.";
        } else if(g==1){
            line1="Watch the four lights. Tap them back";
            line2="in the same order. Finish five rounds.";
        } else {
            line1="Hold and slide to aim. Lift to launch.";
            line2="Fly through four hoops. Three misses end it.";
        }
        c.center(Text,247,190,line1);c.center(Text,247,211,line2);
    }else if(w.view==View::Pause) {
        page(c,"Paused");companion(w,c,247,145,141);
        c.center(Pen,247,215,gameTitle(w,g));
    }else{
        page(c,w.won?"Mission complete!":"Good flight!");
        if(w.won)c.blit(Medal,246,121,292);else companion(w,c,247,124,102);
        c.glyph(Text,118,205,"Score");c.glyph(Title,173,208,Number(w.score));
        c.glyph(Text,269,205,"Best");c.glyph(Title,318,208,Number(w.book().best[g]));
        c.center(Pen,247,178,gameTitle(w,g),teal);
    }
    c.button(70,231,144,"Games",mint);
    c.button(236,231,184,w.view==View::Brief?"Start":w.view==View::Pause?"Resume":"Try again",gold);
}

void bar(Canvas c,int x,int y,int w,int n,int total,Color color) {
    c.pill(x,y,w,15,ink,6);
    int size=(w-6)*n/total;
    if(size)c.pill(x+3,y+3,size,9,color,4);
    c.circle(x+3+size,y+7,10,ink);c.circle(x+3+size,y+6,7,paper);
}
void settings(const World &w,Canvas c){
    page(c,"Controls");
    c.glyph(Pen,72,108,"Light");
    bar(c,194,94,214,w.light-1,9,gold);
    c.button(69,133,156,w.still?"Motion off":"Motion on",w.still?paper:mint,Text);
    c.button(241,133,183,"Flip display",paper,Text);
    c.button(69,191,156,w.sky()?"Visit Rocky":"Fly with Snoopy",gold,Text);
    c.button(241,191,183,"Board check",mint,Text);
    c.center(Small,247,263,"Unplugging resets scores and controls.",muted);
}

void soundPage(const World &w,Canvas c) {
    page(c,"Sound");
    c.glyph(Pen,70,108,"Level");
    c.button(135,78,40,"-",paper);bar(c,185,92,167,w.volume,10,mint);
    c.button(366,78,50,"+",paper);
    c.button(68,134,159,w.quiet?"Effects off":"Effects on",w.quiet?paper:mint,Text);
    c.button(242,134,181,w.hint&&w.soundTest?"Testing...":"Test speaker",paper,Text);
    c.button(68,190,166,"Bluetooth",w.hw.live==Route::Bluetooth?mint:gold,Text);
    c.button(245,190,178,"USB speaker",w.hw.live==Route::USB?mint:gold,Text);
    const char *msg=w.hw.simulator?"Preview uses your laptop speakers.":"Bluetooth for files. USB for phone audio.";
    if(!w.hw.codec) msg="Audio codec not found. Check the board.";
    else if(w.hw.live!=Route::Local)msg=w.hw.live==Route::Bluetooth?"Tap Bluetooth to manage the link.":"USB active. Tap USB to stop it.";
    if(w.hw.audioError)msg="Source unavailable. Tap to retry.";
    if(w.hint && !w.soundTest && w.hw.codec)msg="Stop the active source before switching.";
    c.center(Small,246,261,msg,teal);
}
void routePage(const World &w,Canvas c) {
    bool radio=w.view==View::Wireless;
    page(c,radio?"Bluetooth":"USB speaker");
    if(w.hw.simulator) {
        c.center(Pen,245,107,"Laptop preview",teal);
        c.center(Text,245,142,radio?"On the board, use Porthole Link":"On the board, connect a USB host");
        c.center(Text,245,166,radio?"to play a file over Bluetooth.":"and choose Porthole Speaker.");
        c.center(Small,245,203,"Use the preview's file picker to try playback.");
    }else if(w.hw.audioError || w.hw.live!=w.requested) {
        c.center(Pen,245,120,w.hw.audioError?"Connection unavailable":"Starting...");
        c.center(Text,245,165,w.hw.audioError?"Stop, then retry or press RESET.":"Keep the board powered.");
    }else if(radio) {
        c.center(Title,246,103,w.hw.device,teal);
        if(w.hw.connected){
            c.center(Text,246,132,w.hw.playing?"Playing over Bluetooth":"Connected to Porthole Link");
            c.pill(128,147,236,27,ink,7);
            for(int i=0;i<22;i++)
                c.rect(137+10*i,153,7,15,i*100<22*w.hw.level?(i<18?mint:gold):blue);
            c.center(Small,246,201,w.hw.playing?"Tap Keep on to return to your window.":
                     w.hw.buffered?"Filling the audio buffer...":"Choose a file and press play in the app.",muted);
        }else if(w.hw.passkey[0]){
            c.center(Text,246,135,"Enter this code on your phone or Mac.");
            c.pill(170,146,152,42,ink);
            for(int i=0;i<6;i++){
                char digit[]={w.hw.passkey[i],0};
                c.center(Title,191+22*i,177,digit,i<3?white:gold);
            }
            c.center(Small,246,211,"The code changes with each connection.",muted);
        }else{
            c.center(Text,246,139,"Open Porthole Link on iPhone or Mac.");
            c.center(Text,246,165,"Choose the name above to pair.");
            c.center(Small,246,204,"For audio from other apps, use USB speaker.",muted);
        }
    }else{
        c.center(Text,247,102,"Use a data cable to a phone or Mac.");
        c.center(Text,247,131,"Choose the audio output");
        c.center(Title,247,168,"Porthole Speaker",teal);
        c.center(Small,247,205,w.hw.playing?"Receiving audio":w.hw.connected?"Connected. Start playback.":"Waiting for a USB audio host.",muted);
    }
    c.button(71,232,150,"Stop",pink);c.button(247,232,172,"Keep on",mint);
}
void diagnostic(const World &w,Canvas c) {
    c.rect(0,0,480,320,ink);
    for(int i=0;i<4;i++){
        int x=i%2?448:31,y=i>1?288:31;
        c.circle(x,y,25,(w.corner&(1u<<i))?mint:paper);
        c.stroke(x-14,y,x+14,y,1,ink);c.stroke(x,y-14,x,y+14,1,ink);
    }
    c.center(Pen,240,37,"Tap the four corners",paper);
    c.rect(95,57,96,20,rgb(0xff0000));c.rect(191,57,96,20,rgb(0x00ff00));c.rect(287,57,96,20,rgb(0x0000ff));
    c.center(Small,144,94,"Red",white);c.center(Small,239,94,"Green",white);c.center(Small,335,94,"Blue",white);
    c.glyph(Text,97,122,"Flash MB",white);c.glyph(Text,193,122,Number(w.hw.flashMB),mint);
    c.glyph(Text,248,122,"RAM MB",white);c.glyph(Text,337,122,Number(w.hw.ramMB),mint);
    c.glyph(Text,97,152,"Touch",white);c.glyph(Text,170,152,w.hw.touch?"OK":"Check",w.hw.touch?mint:pink);
    c.glyph(Text,248,152,"ES8311",white);c.glyph(Text,327,152,w.hw.codec?"OK":"Check",w.hw.codec?mint:pink);
    c.glyph(Text,97,184,"X",white);c.glyph(Text,117,184,Number(w.px),gold);
    c.glyph(Text,168,184,"Y",white);c.glyph(Text,190,184,Number(w.py),gold);
    c.glyph(Text,248,184,"FPS",white);c.glyph(Text,313,184,Number(w.hw.fps),gold);
    c.button(96,215,133,"Speaker",gold);c.button(252,215,130,"Close",mint);
    c.center(Small,240,287,w.hw.simulator?"SIMULATED READINGS":w.corner==15?"Corners complete":"BOOT flips the view",paper);
    if(w.down)c.circle(w.px,w.py,6,pink);
}
void hud(const World &w,Canvas c){
    c.pill(9,6,402,40,ink);
    c.glyph(Pen,22,34,gameTitle(w,int(w.game)),paper);
    c.glyph(Pen,183,34,Number(w.score),gold);
    c.glyph(Pen,208,34,w.view==View::Chase?"/ 12":w.view==View::Ring?"/ 4":"/ 5",white);
    if(w.view==View::Chase){
        c.glyph(Text,267,32,Number((w.remaining+999)/1000),w.remaining>5000?white:pink);
        c.glyph(Text,290,32,"s",white);
    }
    for(int i=0;i<w.lives;i++)c.blit(Heart,333+i*27,26,215);
    c.pill(422,5,49,42,ink);c.rect(438,16,6,20,white);c.rect(449,16,6,20,white);
}
void activeGame(const World &w,Canvas c){
    c.backdrop(w.sky()?SkyGame:SpaceGame);
    if(w.view==View::Chase){
        if(!w.still)for(int i=0;i<12;i++){
            int x=504-int((w.now/5+i*131u)%535);
            c.stroke(x,60+i*21,x+12,60+i*21,0,white);
        }
        for(const auto &a:w.items)if(a.live)c.blit(a.bad?(w.sky()?Storm:Rock):(w.sky()?Letter:Star),a.x/100,a.y,262);
        if(!w.invincible || (w.invincible/90)%2)companion(w,c,94,w.runnerY/100,w.sky()?72:82);
        if(w.elapsed<1750){c.pill(136,271,208,34,ink);c.center(Text,240,294,"Drag up or down",white);}
    }else if(w.view==View::Echo) {
        const Color colors[]={gold,mint,pink,rgb(0xb4b4ff)};
        for(int i=0;i<4;i++){
            int x=(i%2)?327:27,y=i<2?71:187;
            const bool on=i==w.lit&&w.litMs>0;
            const auto &entry=entries[i+4*w.sky()];
            c.pill(x-4,y-4,134,109,on?white:ink,14);
            c.pill(x,y,126,101,on?colors[i]:blue,10);
            c.blit(entry.image,x+64,y+51,entry.scale*(on?86:56)/100);
            c.circle(x+15,y+15,11,on?white:colors[i]);
            c.center(Small,x+15,y+19,Number(i+1));
        }
        companion(w,c,240,143,145);
        c.pill(165,211,150,36,ink);c.center(Pen,240,237,w.blink?"Try again":w.showing?"Watch":"Your turn",w.showing?gold:mint);
        for(int i=0;i<w.count;i++)c.circle(240+(i*2-w.count+1)*10,265,6,i<(w.showing?w.showAt:w.answer)?gold:blue);
    }else{
        Point goal=w.target();c.blit(Hoop,goal.x,goal.y,283);
        c.pill(25,257,99,12,ink);
        if(!w.flying && !w.delay) {
            int x=7200,y=23500,v=w.shotVY;
            for(int i=1;i<220 && x<48000;i++){
                x+=w.shotVX;y+=v;v+=3;
                if(i%5==0 && y>=5200 && y<32000) {
                    c.circle(x/100,y/100,3,ink);c.circle(x/100,y/100,2,gold);
                }
            }
            c.pill(102,276,276,34,ink);c.center(Text,240,299,"Slide to aim. Release to fly.",white);
        }
        companion(w,c,w.ballX/100,w.ballY/100,w.sky()?51:60);
        c.stroke(goal.x-10,goal.y-8,goal.x-10,goal.y+8,2,gold);
    }
    burst(w,c);hud(w,c);
    if(w.blink){c.pill(182,53,116,27,ink);c.center(Text,240,73,"Miss!",pink);}
}
} // namespace

void paint(const World &w, Canvas c) {
    if(w.view==View::Window){window(w,c);return;}
    if(w.inGame()){activeGame(w,c);return;}
    if(w.view==View::Diagnostic){diagnostic(w,c);return;}
    c.backdrop(w.sky()?Sky:Orbit);
    skyMotion(w,c);c.trim(w.sky());
    switch(w.view){
        case View::Log:logPage(w,c);break;
        case View::Note:notePage(w,c);break;
        case View::Games:gamesPage(w,c);break;
        case View::Brief:case View::Pause:case View::Result:gameSheet(w,c);break;
        case View::Sound:soundPage(w,c);break;
        case View::Wireless:case View::Cable:routePage(w,c);break;
        case View::Settings:settings(w,c);break;
        default:break;
    }
}
}
