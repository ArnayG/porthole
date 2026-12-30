// QEMU only. A local synthetic voice MP3 occupies the audio bytes.
// Station 1 interleaves ICY; station 60 uses the mock HTTPS JSON reply.
extern const uint8_t talk[] asm("_binary_talk_mp3_start");
extern const uint8_t talkEnd[] asm("_binary_talk_mp3_end");
struct Client {
    int interval=0,until=0,meta=0;
    bool first=true;
    size_t at=0;
    bool connect(const char *url){
        if(!std::strcmp(url,port::stations[0].url)){
            until=interval=1024;return true;
        }
        return !std::strcmp(url,port::stations[port::stationCount-1].url);
    }
    int read(uint8_t *buf,int size){
        static constexpr char label[64]="StreamTitle='North Ferry - Moonlit Postcards';StreamUrl='';";
        for(int i=0;i<size;i++){
            if(meta>0){
                buf[i]=label[64-meta];--meta;continue;
            }
            if(interval&&!until){
                buf[i]=first?4:0;meta=first?64:0;first=false;until=interval;
                continue;
            }
            if(interval)--until;
            buf[i]=talk[at++];
            if(at==size_t(talkEnd-talk))at=0;
        }
        return size;
    }
};
