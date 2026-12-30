// For QEMU only. Replaces the TLS endpoint, not the MP3 decoder, task,
// resampler, FIFO, mixer or codec interface. This cannot open any socket.
extern const uint8_t talk[] asm("_binary_talk_mp3_start");
extern const uint8_t talkEnd[] asm("_binary_talk_mp3_end");
struct Client {
    int interval=0;size_t at=0;
    bool connect(const char *url){return !std::strcmp(url,port::stations[0].url) || !std::strcmp(url,port::stations[port::stationCount-1].url);}
    int read(uint8_t *buf,int size){
        for(int i=0;i<size;i++){
            buf[i]=talk[at++];
            if(at==size_t(talkEnd-talk))at=0;
        }
        return size;
    }
};
