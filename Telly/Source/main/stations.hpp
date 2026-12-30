#pragma once
#include <cstdint>
#include "track.hpp"

namespace port {
// Stable IDs for the saved dial and stars. Keep the first three legacy IDs.
// No media, listening history or network access is needed to browse the guide.
struct Station {
    const char *name,*style,*url;
    // The second attempt can use SomaFM's alternate TLS server. Keep this
    // bound to the published pair, with no redirects or external input.
    const char *address(bool alternate,char (&buffer)[96])const;
};
inline constexpr Station stations[]={
    // News & campus
    {"KQED","San Francisco news","https://streams.kqed.org/kqedradio.mp3"},
    {"NPR","Program Stream","https://npr-ice.streamguys1.com/live.mp3"},
    {"WNYC","New York news","https://fm939.wnyc.org/wnycfm"},
    {"KZSU","Stanford 90.1 FM","https://kzsu-streams.stanford.edu/kzsu-1-128.mp3"},
    // Pop
    {"Power 181","Top 40","https://listen.181fm.com/181-power_128k.mp3"},
    {"UK Top 40","British charts","https://listen.181fm.com/181-uktop40_128k.mp3"},
    {"The Mix","Pop & rock","https://listen.181fm.com/181-themix_128k.mp3"},
    {"The Heart","Love songs","https://listen.181fm.com/181-heart_128k.mp3"},
    // Hip-hop
    {"The Beat","Hip-hop & R&B","https://listen.181fm.com/181-beat_128k.mp3"},
    {"Old School","Classic hip-hop","https://listen.181fm.com/181-oldschool_128k.mp3"},
    {"The Box","Urban hits","https://listen.181fm.com/181-thebox_128k.mp3"},
    {"Fluid","Instrumental beats","https://ice5.somafm.com/fluid-128-mp3"},
    // R&B & soul
    {"True R&B","Modern R&B","https://listen.181fm.com/181-rnb_128k.mp3"},
    {"Classic R&B","Rhythm & blues","https://listen.181fm.com/181-classicrnb_128k.mp3"},
    {"90s R&B","Nineties slow jams","https://listen.181fm.com/181-90srnb_128k.mp3"},
    {"Seven Inch Soul","Vintage soul","https://ice5.somafm.com/7soul-128-mp3"},
    // Indie
    {"Radio Paradise","Eclectic mix","https://stream.radioparadise.com/mp3-128"},
    {"Indie Pop Rocks!","Indie rock","https://ice5.somafm.com/indiepop-128-mp3"},
    {"PopTron","Indie electronic","https://ice5.somafm.com/poptron-128-mp3"},
    {"The Buzz","Alternative rock","https://listen.181fm.com/181-buzz_128k.mp3"},
    // Rock
    {"The Eagle","Classic rock","https://listen.181fm.com/181-eagle_128k.mp3"},
    {"90s Alternative","Alternative & grunge","https://listen.181fm.com/181-90salt_128k.mp3"},
    {"Hairband","80s glam rock","https://listen.181fm.com/181-hairband_128k.mp3"},
    {"Metal Detector","Heavy metal","https://ice5.somafm.com/metal-128-mp3"},
    // Throwbacks
    {"Good Time","Oldies","https://listen.181fm.com/181-goodtime_128k.mp3"},
    {"Super 70s","Seventies hits","https://listen.181fm.com/181-70s_128k.mp3"},
    {"Awesome 80s","Eighties hits","https://listen.181fm.com/181-awesome80s_128k.mp3"},
    {"Star 90s","Nineties hits","https://listen.181fm.com/181-star90s_128k.mp3"},
    // Country
    {"Kickin' Country","New country","https://listen.181fm.com/181-kickincountry_128k.mp3"},
    {"Real Country","Country classics","https://listen.181fm.com/181-realcountry_128k.mp3"},
    {"90s Country","Nineties country","https://listen.181fm.com/181-90scountry_128k.mp3"},
    {"Front Porch","Bluegrass","https://listen.181fm.com/181-frontporch_128k.mp3"},
    // Folk & blues
    {"Folk Forward","Indie folk","https://ice5.somafm.com/folkfwd-128-mp3"},
    {"Boot Liquor","Americana","https://ice5.somafm.com/bootliquor-128-mp3"},
    {"ThistleRadio","Celtic folk","https://ice5.somafm.com/thistle-128-mp3"},
    {"True Blues","Blues","https://listen.181fm.com/181-blues_128k.mp3"},
    // Jazz
    {"Jazz24","Seattle jazz","https://knkx-live-a.edge.audiocdn.com/6285_128k"},
    {"BeBop Jazz","Bebop","https://listen.181fm.com/181-bebop_128k.mp3"},
    {"Vocal Jazz","Jazz singers","https://listen.181fm.com/181-vocals_128k.mp3"},
    {"Sonic Universe","Modern jazz","https://ice5.somafm.com/sonicuniverse-128-mp3"},
    // World
    {"Bossa Beyond","Brazilian bossa nova","https://ice5.somafm.com/bossa-128-mp3"},
    {"Heavyweight Reggae","Roots & dub","https://ice5.somafm.com/reggae-128-mp3"},
    {"Suburbs of Goa","Global beats","https://ice5.somafm.com/suburbsofgoa-128-mp3"},
    {"Tiki Time","Island lounge","https://ice5.somafm.com/tikitime-128-mp3"},
    // Dance
    {"Energy 98","Dance hits","https://listen.181fm.com/181-energy98_128k.mp3"},
    {"90s Dance","Club classics","https://listen.181fm.com/181-90sdance_128k.mp3"},
    {"Techno Club","House & techno","https://listen.181fm.com/181-technoclub_128k.mp3"},
    {"The Trip","Trance","https://ice5.somafm.com/thetrip-128-mp3"},
    // Electronic
    {"Beat Blender","Deep house","https://ice5.somafm.com/beatblender-128-mp3"},
    {"Space Station Soma","Space electronica","https://ice5.somafm.com/spacestation-128-mp3"},
    {"Dub Step Beyond","Bass music","https://ice5.somafm.com/dubstep-128-mp3"},
    {"Vaporwaves","Synthwave","https://ice5.somafm.com/vaporwaves-128-mp3"},
    // Study
    {"Classical Music","Orchestral","https://listen.181fm.com/181-classical_128k.mp3"},
    {"Classical Guitar","Acoustic guitar","https://listen.181fm.com/181-classicalguitar_128k.mp3"},
    {"Groove Salad","Downtempo","https://ice5.somafm.com/groovesalad-128-mp3"},
    {"Secret Agent","Spy lounge","https://ice5.somafm.com/secretagent-128-mp3"},
    // Wind down
    {"Chilled Out","Chillout","https://listen.181fm.com/181-chilled_128k.mp3"},
    {"Lush","Mellow vocals","https://ice5.somafm.com/lush-128-mp3"},
    {"Deep Space One","Space ambient","https://ice5.somafm.com/deepspaceone-128-mp3"},
    {"Drone Zone","Ambient textures","https://ice5.somafm.com/dronezone-128-mp3"},
};
inline constexpr const char* genres[]={
    "News & campus",
    "Pop",
    "Hip-hop",
    "R&B & soul",
    "Indie",
    "Rock",
    "Throwbacks",
    "Country",
    "Folk & blues",
    "Jazz",
    "World",
    "Dance",
    "Electronic",
    "Study",
    "Wind down",
};
inline constexpr int stationCount=sizeof(stations)/sizeof(stations[0]);
inline constexpr int genreCount=sizeof(genres)/sizeof(genres[0]);
inline constexpr int perPage=4;
static_assert(stationCount==genreCount*perPage && genreCount<=15);
enum class Air { Silent, Dialing, Buffering, Playing, Retry, Failed };
enum class Guide { Dial, All, Favorites, Genres, Song };

// Packet and status words are shared with the receiver on the other core.
// Leave the top 3 bits free so appending a status cannot truncate the session.
inline constexpr unsigned stationBits=6, stationMask=(1u<<stationBits)-1;
static_assert(stationCount<=int(stationMask)+1 && unsigned(Air::Failed)<8);
inline constexpr uint64_t favoriteMask=UINT64_MAX>>(64-stationCount);
struct Tuner {
    int selected=0,level=0,nap=0;
    bool wanted=false;
    Air status=Air::Silent;
    int64_t sleepAt=0;
    unsigned session=0;
    uint64_t favorites=0;
    bool changed=false,onlyFavorites=false,genresFromDial=false;
    Guide view=Guide::Dial;
    int sheet=0,dir=1;
    int64_t tunedAt=-1000,starAt=-1000;
    int starred=-1;
    Track track{};
    int64_t trackSince=0,feedExpiry=0; // start of visible scroll cycle and independent web expiry
    bool onAir()const{return wanted&&status==Air::Playing&&track.present();}
    bool player()const{return view==Guide::Dial||view==Guide::Song;}
    void forgetTrack(){track={};trackSince=feedExpiry=0;if(view==Guide::Song)view=Guide::Dial;}
    bool updateTrack(unsigned source,const Track &incoming,int64_t now,bool feed=false){
        if(!source||source!=tag())return false;
        // A complete in-stream credit wins over a slow web response. Some
        // streams send only a station ID, so allow the broadcaster's feed
        // to improve an unpaired label without replacing it with a blank.
        if(feed&&(status!=Air::Playing||(!feedExpiry&&track.present()&&
                 (track.artist[0]||!incoming.artist[0]))))return false;
        feedExpiry=feed&&incoming.present()?now+90000:0;
        if(track==incoming)return false;
        if(!incoming.present()){forgetTrack();return true;}
        track=incoming;trackSince=now;
        return true;
    }
    const Station &station()const{return stations[selected];}
    static constexpr uint64_t bit(int id){return unsigned(id)<stationCount?uint64_t(1)<<id:0;}
    bool saved(int id)const{return (favorites&bit(id))!=0;}
    int count()const{return __builtin_popcountll(favorites);}
    int rank(int id)const{return __builtin_popcountll(favorites&(bit(id)-1));}
    int presetAt(int pos)const{
        uint64_t mask=favorites;
        for(int i=0;mask&&i<pos;++i)mask&=mask-1;
        return mask?__builtin_ctzll(mask):-1;
    }
    int pages()const{return view==Guide::Favorites?(count()+perPage-1)/perPage:genreCount;}
    int row(int i)const{
        const int n=perPage*sheet+i;
        return view==Guide::Favorites?presetAt(n):n;
    }
    void normalize(){
        if(!saved(selected))onlyFavorites=false;
        if(sheet>=pages())sheet=pages()?pages()-1:0;
    }
    void star(int id,int64_t now){
        if(!bit(id))return;
        favorites^=bit(id);changed=true;
        starAt=now;starred=id;
        normalize();
    }
    void browse(Guide list){
        view=list;
        sheet=list==Guide::Favorites?(saved(selected)?rank(selected)/perPage:0):selected/perPage;
    }
    void turn(int step){
        const int n=pages();
        if(n>1){sheet=(sheet+n+step)%n;dir=step;}
    }
    void stop(Air state=Air::Silent){
        forgetTrack();wanted=false;status=state;level=0;sleepAt=0;nap=0;
    }
    static constexpr unsigned maxSession=UINT32_MAX>>(3+stationBits);
    unsigned tag()const{return wanted?(session<<stationBits)|unsigned(selected):0;}
    void start(){
        if(++session>maxSession)session=1;
        forgetTrack();wanted=true;status=Air::Dialing;level=0;
    }
    void tune(int id,bool favoritesMode,int64_t now,int direction){
        if(!bit(id))return;
        onlyFavorites=favoritesMode&&saved(id);
        if(id==selected)return;
        selected=id;dir=direction;tunedAt=now;
        if(wanted)start();else stop();
    }
    void step(int direction,int64_t now){
        const int n=onlyFavorites?count():stationCount;
        if(n<=1)return;
        int i=((onlyFavorites?rank(selected):selected)+n+direction)%n;
        tune(onlyFavorites?presetAt(i):i,onlyFavorites,now,direction);
    }
    // Gain in Q8. Switching stations keeps the existing deadline.
    int fade(int64_t now)const{
        if(!sleepAt||sleepAt-now>=20000)return 256;
        if(sleepAt<=now)return 0;
        return int((sleepAt-now)*256/20000);
    }
    void sleep(int64_t now){
        nap=nap==0?15:nap==15?30:nap==30?60:0;
        sleepAt=nap?now+60000LL*nap:0;
    }
};
}
