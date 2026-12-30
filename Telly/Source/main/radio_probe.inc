// Power-on test: no device input, no speaker output and no dispatch.
// Model ordinary talk from the speaker with a 4 ms acoustic path, plus a
// weaker, delayed reflection. Add a second voice saying the full command
// only after the adaptive filter has had time to settle.
extern const uint8_t interruptClip[] asm("_binary_interrupt_ima_start");
extern const uint8_t interruptEnd[] asm("_binary_interrupt_ima_end");
void probeRadio(Ear &unit){
    constexpr int start=210;
    int16_t mic[frames]{},ref[frames]{},clean[frames]{};
    int16_t echo[256]{};
    int wakeAt=-1,stopAt=-1,early=0,tick=0;
    int64_t spent=0;
    Ima local;
    const int length=int(interruptEnd-interruptClip)*2;
    const auto &speakerClip=probes[3];
    for(int j=0;j<start+length/frames+67;j++){
        for(int i=0;i<frames;i++){
            const int n=j*frames+i;
            const int k=n-start*frames;
            int16_t source=words::decode[referenceClip[speakerClip.start+n%speakerClip.bytes]];
            ref[i]=int16_t(source/(wakeAt<0?2:20));
            echo[n&255]=ref[i];
            const int nearEnd=(k>=0&&k<length)?local.read(interruptClip,k)/3:0;
            mic[i]=int16_t(nearEnd+echo[(n+192)&255]/2+echo[(n+55)&255]/8);
        }
        auto then=esp_timer_get_time();
        unit.write(mic,ref);
        while(unit.pop(clean)){
            auto word=unit.classify(clean,1);
            if(tick<start){
                if(word!=telly::air::Word::None)++early;
            }else if(word==telly::air::Word::Name && wakeAt<0)wakeAt=tick;
            else if((word==telly::air::Word::Stop || word==telly::air::Word::Complete) && wakeAt>=0 && tick-wakeAt>=20 && stopAt<0)stopAt=tick;
            ++tick;
        }
        spent+=esp_timer_get_time()-then;
        if(!(j%16))vTaskDelay(1);
    }
    ESP_LOGI(tag,"Synthetic radio echo: wake=%d stop=%d early=%d dsp=%dms/%dms",
        wakeAt>=0,stopAt>=0,early,int(spent/1000),tick*10);
    unit.reset();
}
