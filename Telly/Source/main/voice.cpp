#include "voice.hpp"
#include "test_input.hpp"
#include "timer_words.hpp"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "model_path.h"
#include "esp_wn_models.h"
#include "esp_mn_models.h"
#include "esp_mn_speech_commands.h"
#include <atomic>
#include <cstdio>
#include <cstring>

namespace board {
namespace {
using C=port::Command;
constexpr auto tag="voice";
std::atomic<int> readiness{0};
// RTC memory survives a software restart, but no flash writes are needed.
RTC_NOINIT_ATTR volatile uint32_t bootGuard;
constexpr uint32_t guard=0x57494c4c;
const esp_wn_iface_t *wn=nullptr;
esp_mn_iface_t *mn=nullptr;
model_iface_data_t *wakeModel=nullptr,*commandModel=nullptr;
alignas(16) int16_t chunk[1024];
int wakeFrame=0,wordFrame=0,used=0;
int previousStrength=-1;
void applyStrength(int mode){
    if(previousStrength==mode||!wn||!wakeModel)return;
    previousStrength=mode;
    constexpr float threshold[3]={.625f,.535f,.455f};
    if(wn->set_det_threshold){
        const int ok=wn->set_det_threshold(wakeModel,threshold[port::clamp(mode,0,2)],1);
        if(!ok)ESP_LOGW(tag,"Wake threshold unavailable. Gain adjustment remains active.");
    }
}
bool listening=false;
int commandSamples=0,quietSamples=0,nextReview=0;
extern const uint8_t probe[] asm("_binary_test_input_bin_start");
extern const uint8_t probeEnd[] asm("_binary_test_input_bin_end");

struct Entry {C id;const char *phrase;};
const Entry fixed[]={
 {C::Nook,"OPEN THE CABIN"},{C::Nook,"GO TO THE CABIN"},
 {C::Study,"STUDY WITH ME"},{C::Study,"START A FOCUS TIMER"},
 {C::Tea,"TAKE A BREAK"},{C::Tea,"START A SHORT BREAK"},
 {C::Breathe,"BREATHE WITH ME"},{C::Breathe,"START BREATHING"},
 {C::Time,"WHAT TIME IS IT"},{C::Time,"TELL ME THE TIME"},
 {C::Morning,"GOOD MORNING"},{C::Morning,"MORNING REPORT"},
 {C::Forecast,"WHAT IS THE WEATHER"},{C::Forecast,"SHOW THE WEATHER"},
 {C::Forecast,"WHATS THE WEATHER"},{C::Forecast,"WEATHER REPORT"},
 {C::Forecast,"WHAT IS THE FORECAST"},
 {C::Timer,"SHOW MY TIMER"},{C::Remaining,"HOW MUCH TIME IS LEFT"},
 {C::Remaining,"TIME REMAINING"},{C::Pause,"PAUSE THE TIMER"},{C::Resume,"RESUME THE TIMER"},
 {C::Cancel,"CANCEL THE TIMER"},{C::Cancel,"STOP THE TIMER"},
 {C::Again,"REPEAT THE TIMER"},{C::Finish,"ALL DONE"},
 {C::FiveSeconds,"SET A FIVE SECOND TIMER"},
 {C::Night,"GOOD NIGHT"},{C::Night,"TURN ON NIGHT MODE"},
 {C::Rain,"PLAY RAIN SOUNDS"},{C::Rain,"START RAIN SOUNDS"},
 {C::Silence,"STOP THE RAIN"},{C::Silence,"STOP PLAYING"},
 {C::Message,"PLAY MY MESSAGE"},{C::Message,"PLAY MY CHRISTMAS NOTE"},
 {C::Message,"PLAY MY GIFT"},{C::Home,"GO HOME"},{C::Home,"SHOW THE CLOCK"},
 {C::Louder,"VOLUME UP"},{C::Quieter,"VOLUME DOWN"},
 {C::MuteMic,"TURN OFF THE MICROPHONE"},{C::MuteMic,"MUTE THE MICROPHONE"},
 {C::Dim,"DIM THE SCREEN"},{C::Bright,"BRIGHTEN THE SCREEN"},{C::Help,"WHAT CAN I SAY"}
};
int addCommands(){
    const char *words[]={"ZERO","ONE","TWO","THREE","FOUR","FIVE","SIX","SEVEN","EIGHT",
        "NINE","TEN","ELEVEN","TWELVE","THIRTEEN","FOURTEEN","FIFTEEN","SIXTEEN",
        "SEVENTEEN","EIGHTEEN","NINETEEN"};
    const char *tens[]={"","","TWENTY","THIRTY","FORTY","FIFTY","SIXTY"};
    int count=0;
    for(auto &item:fixed)if(esp_mn_commands_add(int(item.id),item.phrase)==ESP_OK)count++;
    for(int i=1;i<=60;i++){
        char n[32],speech[32],phrase[62],phones[65];
        if(i<20){
            std::snprintf(n,sizeof n,"%s",words[i]);
        }else{
            std::snprintf(n,sizeof n,"%s%s%s",tens[i/10],i%10?" ":"",i%10?words[i%10]:"");
        }
        willow::timer_words::spell(i,speech);
        std::snprintf(phrase,sizeof phrase,"SET A %s MINUTE TIMER",n);
        std::snprintf(phones,sizeof phones,"SfT c %s MgNcT TiMk",speech);
        if(esp_mn_commands_phoneme_add(30+i,phrase,phones)==ESP_OK)count++;
        std::snprintf(phrase,sizeof phrase,"SET A TIMER FOR %s MINUTE%s",n,i==1?"":"S");
        std::snprintf(phones,sizeof phones,"SfT c TiMk Fk %s MgNcT%s",speech,i==1?"":"S");
        if(esp_mn_commands_phoneme_add(30+i,phrase,phones)==ESP_OK)count++;
        std::snprintf(phrase,sizeof phrase,"%s MINUTE TIMER",n);
        std::snprintf(phones,sizeof phones,"%s MgNcT TiMk",speech);
        if(esp_mn_commands_phoneme_add(30+i,phrase,phones)==ESP_OK)count++;
        vTaskDelay(1);
    }
    return count;
}
void reset(bool command){
    used=0;listening=command;
    commandSamples=quietSamples=0;
    nextReview=16000*2;
    // WakeNet 9's single-channel Telly TTS profile has no matching queue
    // for clean(). Continue streaming across detections as in the SDK sample.
    std::memset(chunk,0,sizeof chunk);
    if(mn&&commandModel&&mn->clean)mn->clean(commandModel);
}
C step(const int16_t *data,int n,bool bypass){
    if(bypass)reset(true);
    while(n>0){
        const int length=listening?wordFrame:wakeFrame;
        const int take=port::min(n,length-used);
        std::memcpy(chunk+used,data,take*sizeof(int16_t));
        used+=take;data+=take;n-=take;
        if(used!=length)continue;
        used=0;
        if(!listening){
            if(wn->detect(wakeModel,chunk)==WAKENET_DETECTED)reset(true);
        }else{
            commandSamples+=length;
            int peak=0;
            for(int i=0;i<length;++i){
                int v=chunk[i];if(v<0)v=-v;
                if(v>peak)peak=v;
            }
            quietSamples=(peak<700)?quietSamples+length:0;
            const auto result=mn->detect(commandModel,chunk);
            const bool detected=result==ESP_MN_STATE_DETECTED;
            // Bound the listening window even when the model never times out.
            const bool done=result==ESP_MN_STATE_TIMEOUT || commandSamples>=16000*6;
            const bool review=commandSamples>=nextReview &&
                              (quietSamples>=8000 || commandSamples>=16000*4);
            if(detected || done || review){
                nextReview=commandSamples+9600;
                const auto *hit=mn->get_results(commandModel);
                int id=(detected && hit && hit->num>0)?hit->command_id[0]:0;
                if(id>=31 && id<=90)id=int(C::Minutes)+id-30;
                if(!id && hit){
                    const int minutes=willow::timer_words::minutes(hit->raw_string,sizeof hit->raw_string);
                    if(minutes)id=int(C::Minutes)+minutes;
                }
                if(id || done || detected){
                    reset(false);
                    return C(id);
                }
            }
        }
    }
    return C::Invalid;
}
void softwareProbe(){
    alignas(16) int16_t samples[256]{};
    bool woke=false;
    int heard=0;
    // Feed only embedded synthetic PCM. Wait past the recognizer endpoint
    // for each command. Nothing here can execute an action or open the mic.
    for(const auto &p:probes){
        if(!p.command&&woke)continue;
        if(p.start<0 || p.bytes<1 || size_t(p.start)+size_t(p.bytes)>size_t(probeEnd-probe))break;
        reset(p.command!=0);
        int id=0;int n=0;
        const int until=p.command?97000:p.bytes+33000;
        while(n<until){
            for(int i=0;i<256;++i){
                int k=n+i-9000;
                samples[i]=(k<0||k>=p.bytes)?0:words::decode[probe[p.start+k]];
            }
            n+=256;
            const C c=step(samples,256,false);
            if(!p.command && listening){woke=true;break;}
            if(c!=C::Invalid || (p.command&&!listening)){id=int(c);break;}
            if(n%4096==0)vTaskDelay(1);
        }
        if(p.command==103 && id==103)heard=id;
    }
    reset(false);
    ESP_LOGI(tag,"Built-in synthetic test only: wake=%d timer=%d (expected 103), mic off",int(woke),heard);
}
bool setup(){
    auto *models=esp_srmodel_init("model");
    if(!models)return false;
    char *wake=esp_srmodel_filter(models,ESP_WN_PREFIX,"hitelly");
    char *word=esp_srmodel_filter(models,ESP_MN_PREFIX,ESP_MN_ENGLISH);
    if(!wake||!word)return false;
    wn=esp_wn_handle_from_name(wake);mn=esp_mn_handle_from_name(word);
    if(!wn||!mn)return false;
    wakeModel=wn->create(wake,DET_MODE_90);
    commandModel=mn->create(word,5500);
    if(!wakeModel||!commandModel)return false;
    wakeFrame=wn->get_samp_chunksize(wakeModel);
    wordFrame=mn->get_samp_chunksize(commandModel);
    if(wakeFrame<=0||wakeFrame>1024||wordFrame<=0||wordFrame>1024||
       wn->get_samp_rate(wakeModel)!=16000||mn->get_samp_rate(commandModel)!=16000)return false;
    if(esp_mn_commands_alloc(mn,commandModel)!=ESP_OK)return false;
    const int n=addCommands();
    auto *err=esp_mn_commands_update();
    ESP_LOGI(tag,"Models %s + %s, %d phrases, errors %d, buffers %d/%d",wake,word,n,err?err->num:0,wakeFrame,wordFrame);
    if((err&&err->num)||n!=225)return false;
    applyStrength(1);
    softwareProbe();
    return true;
}
void startTask(void*){
    const bool ok=setup();
    ESP_LOGI(tag,"Speech ready=%d. Free RAM %u internal, %u external. Stack spare %u",
          int(ok),unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
          unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    bootGuard=0;
    readiness.store(ok?1:-1);
    vTaskDelete(nullptr);
}
}
void startVoice(){
    const auto why=esp_reset_reason();
    if(bootGuard==guard && (why==ESP_RST_PANIC || why==ESP_RST_INT_WDT ||
       why==ESP_RST_TASK_WDT || why==ESP_RST_WDT || why==ESP_RST_SW)){
        bootGuard=0;readiness=-1;
        ESP_LOGE(tag,"Previous speech start interrupted. Touch remains available.");
        return;
    }
    bootGuard=guard;
    if(xTaskCreatePinnedToCore(startTask,"willow-init",16384,nullptr,2,nullptr,0)!=pdPASS){bootGuard=0;readiness=-1;}
}
bool voiceReady(){return readiness==1;}
bool voiceFailed(){return readiness==-1;}
bool awaitingCommand(){return voiceReady()&&listening;}
void clearRecognition(){if(voiceReady())reset(false);}
void configureWake(int sensitivity){if(voiceReady())applyStrength(sensitivity);}
port::Command recognize(const int16_t *data,int n,bool bypass){
    return voiceReady()?step(data,n,bypass):C::Invalid;
}
}

