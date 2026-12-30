#include "net.hpp"
#include "weather.hpp"
#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_partition.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <atomic>
#include <ctime>
#include <cstring>

namespace board {
namespace {
using L=port::Link;
using R=port::Request;
constexpr char partition[]="connect";
constexpr int64_t minute=60*1000;
constexpr int64_t minEpoch=1700000000;
int64_t ms(){return esp_timer_get_time()/1000;}
void wipe(void *address,size_t n){
    auto bytes=static_cast<volatile uint8_t*>(address);
    while(n--)*bytes++=0;
}
struct Profile {
    uint32_t version=1;
    char ssid[33]{},password[64]{};
    sky::Location city{};
    // Version 1 always uses a protected personal network. Version 2 is
    // the one explicit campus registration flow. No other open joins.
    bool campus()const{
        return version==2 && !std::memcmp(ssid,"Stanford",9) && !password[0];
    }
    bool valid()const{
        if(!ssid[0] || ssid[32] || password[63] || (city.name[0] && !city.valid()))return false;
        return campus() || (version==1 && std::strlen(password)>=8);
    }
};
struct Job {
    unsigned serial=0;
    R request=R::None;
    Profile network{};
    bool remember=false;
    char name[41]{};
};
struct Reply {
    unsigned serial=0;
    L state=L::Off;
    port::Weather weather{};
    bool linked=false,saved=false,storageError=false;
};
struct Song {unsigned tag;port::Track track;};
QueueHandle_t jobs=nullptr,mail=nullptr,musicMail=nullptr;
std::atomic<unsigned> needSong{0};
std::atomic<unsigned> current{0};
std::atomic<bool> address{false},lost{false},clockSet{false};
bool running=false;
bool initialized=false,haveSTA=false,sntp=false,started=false;
bool loaded=false,partitionOpen=false,autoRetry=false;
Profile profile{};
Reply update{};
sky::Location pending{};
int64_t retryAt=0,nextForecast=0,connectionTried=0,nextRefresh=0;
int failures=0;

bool openPartition(){
    if(!partitionOpen)partitionOpen=nvs_flash_init_partition(partition)==ESP_OK;
    return partitionOpen;
}
bool readProfile(){
    auto *space=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_NVS,partition);
    if(!space)return false;
    uint32_t header=0;
    // A fresh, offline device never initializes the network partition.
    bool blank=true;
    for(unsigned at=0;at<space->size;at+=4096){
        if(esp_partition_read(space,at,&header,sizeof header)!=ESP_OK)return false;
        if(header!=UINT32_MAX){blank=false;break;}
    }
    if(blank||!openPartition())return false;
    nvs_handle_t handle=0;
    if(nvs_open_from_partition(partition,"willow",NVS_READONLY,&handle)!=ESP_OK)return false;
    size_t n=sizeof profile;
    const bool ok=nvs_get_blob(handle,"wifi",&profile,&n)==ESP_OK && n==sizeof profile && profile.valid();
    nvs_close(handle);
    if(!ok)wipe(&profile,sizeof profile);
    return ok;
}
bool storeProfile(){
    if(!profile.valid()||!openPartition())return false;
    nvs_handle_t handle=0;
    if(nvs_open_from_partition(partition,"willow",NVS_READWRITE,&handle)!=ESP_OK)return false;
    const bool ok=nvs_set_blob(handle,"wifi",&profile,sizeof profile)==ESP_OK && nvs_commit(handle)==ESP_OK;
    nvs_close(handle);return ok;
}
// Dedicated NVS area. Forget erases the pages themselves, including earlier
// revisions of the password, without touching controls or the greeting.
bool clearProfile(){
    if(partitionOpen){
        if(nvs_flash_deinit_partition(partition)!=ESP_OK)return false;
        partitionOpen=false;
    }
    return nvs_flash_erase_partition(partition)==ESP_OK;
}
void post(L s){
    if(update.serial!=current)return;
    update.state=s;update.linked=address;update.saved=loaded;
    xQueueOverwrite(mail,&update);
}
void handleEvent(void*,esp_event_base_t base,int32_t id,void*){
    if(base==IP_EVENT && id==IP_EVENT_STA_GOT_IP){lost=false;address=true;}
    if(base==WIFI_EVENT && id==WIFI_EVENT_STA_DISCONNECTED){address=false;lost=true;}
}
void sync(struct timeval *){clockSet=true;}
bool ensureRadio(){
    if(!initialized){
        esp_log_level_set("wifi",ESP_LOG_NONE);
        esp_log_level_set("esp_netif_handlers",ESP_LOG_NONE);
        esp_log_level_set("HTTP_CLIENT",ESP_LOG_NONE);
        if(esp_netif_init()!=ESP_OK)return false;
        const auto status=esp_event_loop_create_default();
        if(status!=ESP_OK&&status!=ESP_ERR_INVALID_STATE)return false;
        if(!esp_netif_create_default_wifi_sta())return false;
        if(esp_event_handler_register(WIFI_EVENT,WIFI_EVENT_STA_DISCONNECTED,handleEvent,nullptr)!=ESP_OK||
           esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,handleEvent,nullptr)!=ESP_OK)return false;
        initialized=true;
    }
    if(!haveSTA){
        wifi_init_config_t cfg=WIFI_INIT_CONFIG_DEFAULT();
        cfg.nvs_enable=0;
        if(esp_wifi_init(&cfg)!=ESP_OK)return false;
        if(esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK||esp_wifi_set_mode(WIFI_MODE_STA)!=ESP_OK){
            esp_wifi_deinit();return false;
        }
        haveSTA=true;
    }
    return true;
}
void stopRadio(){
    if(sntp){esp_netif_sntp_deinit();sntp=false;}
    if(started){esp_wifi_disconnect();esp_wifi_stop();started=false;}
    if(haveSTA){esp_wifi_deinit();haveSTA=false;}
    address=false;lost=false;
}
bool connect(){
    if(!profile.valid()||!ensureRadio())return false;
    wifi_config_t sta{};
    std::memcpy(sta.sta.ssid,profile.ssid,sizeof sta.sta.ssid);
    std::memcpy(sta.sta.password,profile.password,sizeof sta.sta.password);
    sta.sta.threshold.authmode=profile.campus()?WIFI_AUTH_OPEN:WIFI_AUTH_WPA2_PSK;
    sta.sta.pmf_cfg.capable=true;
    sta.sta.sae_pwe_h2e=WPA3_SAE_PWE_BOTH;
    const auto ok=esp_wifi_set_config(WIFI_IF_STA,&sta)==ESP_OK;
    wipe(&sta,sizeof sta);
    if(!ok)return false;
    if(!started)started=esp_wifi_start()==ESP_OK;
    if(!started)return false;
    address=false;lost=false;
    if(esp_wifi_connect()!=ESP_OK)return false;
    const int64_t stop=ms()+17000;
    while(!address && !lost && ms()<stop && update.serial==current)vTaskDelay(pdMS_TO_TICKS(80));
    return address && update.serial==current;
}
bool startTime(){
    if(!sntp){
        esp_sntp_config_t config=ESP_NETIF_SNTP_DEFAULT_CONFIG(profile.campus()?"time.stanford.edu":"pool.ntp.org");
        config.sync_cb=sync;
        config.wait_for_sync=false;
        sntp=esp_netif_sntp_init(&config)==ESP_OK;
    }
    if(!sntp)return false;
    const int64_t stop=ms()+12000;
    while(!clockSet && address && ms()<stop && update.serial==current)vTaskDelay(pdMS_TO_TICKS(100));
    return clockSet && std::time(nullptr)>minEpoch;
}
struct Buffer {
    unsigned tuner=0;
    char *data=nullptr;
    size_t size=0;
    bool failed=false;
    Buffer(){data=static_cast<char*>(heap_caps_malloc(sky::responseLimit+1,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));}
    ~Buffer(){if(data){wipe(data,size);heap_caps_free(data);}}
};
esp_err_t collect(esp_http_client_event_t *e){
    auto &buf=*static_cast<Buffer*>(e->user_data);
    if(update.serial!=current||(buf.tuner&&buf.tuner!=needSong.load())){buf.failed=true;return ESP_FAIL;}
    if(e->event_id==HTTP_EVENT_ON_DATA){
        if(e->data_len<0 || size_t(e->data_len)>sky::responseLimit-buf.size){
            buf.failed=true;return ESP_FAIL;
        }
        std::memcpy(buf.data+buf.size,e->data,e->data_len);
        buf.size+=size_t(e->data_len);buf.data[buf.size]=0;
    }
    return ESP_OK;
}
bool download(const char *url,Buffer &body){
    if(!body.data || !address || !clockSet || std::time(nullptr)<=minEpoch || update.serial!=current)return false;
    esp_http_client_config_t cfg{};
    cfg.url=url;cfg.transport_type=HTTP_TRANSPORT_OVER_SSL;
    cfg.crt_bundle_attach=esp_crt_bundle_attach;
    cfg.timeout_ms=body.tuner?4550:8000;cfg.disable_auto_redirect=true;
    cfg.user_data=&body;cfg.event_handler=collect;
    cfg.buffer_size=2048;
    auto client=esp_http_client_init(&cfg);
    if(!client)return false;
    const bool ok=(!body.tuner||esp_http_client_set_header(client,"Accept","application/json")==ESP_OK) &&
        esp_http_client_perform(client)==ESP_OK &&
        esp_http_client_get_status_code(client)==200 && !body.failed && body.size &&
        esp_http_client_is_complete_data_received(client) && update.serial==current;
    esp_http_client_cleanup(client);
    return ok;
}
void forecast(){
    if(!profile.city.valid()){post(L::Online);return;}
    if(!update.weather.havePlace){
        update.weather.havePlace=true;
        std::memcpy(update.weather.place,profile.city.name,sizeof profile.city.name);
    }
    if(!address || !clockSet){post(address?L::NoTime:L::NoWifi);return;}
    nextForecast=ms()+5*minute;
    post(L::Fetching);
    Buffer body;
    char url[384]{};
    if(sky::forecastURL(url,sizeof url,profile.city) && download(url,body) &&
       sky::forecast(body.data,body.size,std::time(nullptr),profile.city,update.weather)){
        nextForecast=ms()+30*minute;
        post(L::Online);
    }else post(L::Error);
}
void search(const char *query){
    if(!address||!clockSet){post(address?L::NoTime:L::NoWifi);return;}
    post(L::Geocoding);
    Buffer body;
    char url[320]{};
    pending={};
    if(!sky::searchURL(url,sizeof url,query)||!download(url,body)){post(L::Error);return;}
    const auto ok=sky::lookup(body.data,body.size,pending,update.weather.candidate);
    post(ok?L::Place:L::NoCity);
}
void ready(){
    post(L::Clock);
    if(!startTime()){
        retryAt=ms()+minute;
        post(L::NoTime);
        return;
    }
    forecast();
}
void reconnect(bool save){
    post(L::Joining);
    if(!connect()){
        if(update.serial!=current)return;
        failures=port::min(5,failures+1);
        retryAt=ms()+(int64_t(10000)<<failures);
        stopRadio();post(L::NoWifi);
        return;
    }
    autoRetry=true;failures=0;
    if(save && !loaded){
        loaded=storeProfile();
        if(!loaded)update.storageError=true;
    }
    ready();
}
void accept(Job &job){
    update.serial=job.serial;
    update.storageError=false;
    if(job.request==R::Forget){
        autoRetry=false;failures=0;retryAt=nextForecast=0;
        stopRadio();pending={};update.weather={};
        wipe(&profile,sizeof profile);
        if(clearProfile())loaded=false;
        else update.storageError=true;
        post(L::Off);return;
    }
    if(job.request==R::Join){
        bool same=profile.valid()&&job.network.version==profile.version&&!std::strcmp(job.network.ssid,profile.ssid);
        if(same && !job.network.password[0])std::memcpy(job.network.password,profile.password,sizeof profile.password);
        if(!job.network.valid()){post(L::NoWifi);return;}
        const bool keep=same && job.remember && loaded && !std::strcmp(job.network.password,profile.password);
        if(same)job.network.city=profile.city;
        if(!job.network.city.valid())
            job.network.city={port::homeLatE4,port::homeLonE4,"Palo Alto, CA"};
        if(!same){update.weather={};pending={};}
        // A session-only join cannot leave old credentials resident in flash.
        if(!keep && (loaded||partitionOpen)){
            if(!clearProfile()){update.storageError=true;post(address?L::Online:L::Off);return;}
            loaded=false;
        }
        stopRadio();profile=job.network;
        autoRetry=keep;
        failures=0;retryAt=nextForecast=0;
        reconnect(job.remember);
    }else if(job.request==R::Place){
        search(job.name);
    }else if(job.request==R::Accept){
        if(!pending.valid()){post(L::NoCity);return;}
        profile.city=pending;pending={};
        update.weather={};
        if(loaded && !storeProfile())update.storageError=true;
        forecast();
    }else if(job.request==R::Refresh){
        forecast();
    }
}
// Use the existing network task, separately from the streaming decoder.
// A static-length mailbox keeps TLS and text processing out of audio/UI.
void checkTitle(){
    static unsigned last=0;
    static int64_t due=0;
    unsigned tag=needSong.load();
    if(tag!=last){last=tag;due=ms()+1050;}
    if(!tag||!musicMail||ms()<due)return;
    const auto station=tag&port::stationMask;
    char url[96];
    if(!sky::songURL(station,url)){due=INT64_MAX;return;}
    Buffer body;body.tuner=tag;
    Song result{tag,{}};
    if(download(url,body)&&tag==needSong.load()&&
       sky::songInfo(station,body.data,body.size,std::time(nullptr),result.track)){
        if(tag==needSong.load())xQueueOverwrite(musicMail,&result);
        due=ms()+25000;
    }else due=ms()+15000;
}
void worker(void*){
    for(;;){
        Job job{};
        if(xQueueReceive(jobs,&job,pdMS_TO_TICKS(350))==pdTRUE){
            if(job.serial==current)accept(job);
            wipe(&job,sizeof job);
            continue;
        }
        if(update.serial!=current || !autoRetry)continue;
        if(!address){
            if(update.linked){post(L::NoWifi);retryAt=ms()+3000;}
            if(ms()>=retryAt){stopRadio();reconnect(false);}
        }else if(update.state==L::NoTime && (clockSet||ms()>=retryAt)){
            ready();
        }else if(nextForecast && ms()>=nextForecast && update.state!=L::Place){
            forecast();
        }else checkTitle();
    }
}
bool dispatch(Job &job){
    if(!running){
        if(!jobs)jobs=xQueueCreate(1,sizeof(Job));
        if(!mail)mail=xQueueCreate(1,sizeof(Reply));
        if(!musicMail)musicMail=xQueueCreate(1,sizeof(Song));
        if(!jobs||!mail||xTaskCreatePinnedToCore(worker,"willow-net",14336,nullptr,3,nullptr,0)!=pdPASS)return false;
        running=true;
    }
    job.serial=++current;
    return xQueueOverwrite(jobs,&job)==pdTRUE;
}
bool clearing=false;
bool switchAfterSync=false;
int64_t previousManual=-1;
}
void initNetwork(port::World &w){
    // Read the stable station address for local display. This does not
    // start Wi-Fi. Never log or put this identifier in a URL or QR code.
    uint8_t sta[6]{};
    if(esp_read_mac(sta,ESP_MAC_WIFI_STA)==ESP_OK){
        std::snprintf(w.hw.station,sizeof w.hw.station,"%02X:%02X:%02X:%02X:%02X:%02X",
            sta[0],sta[1],sta[2],sta[3],sta[4],sta[5]);
    }
    loaded=readProfile();
    w.hw.savedWifi=loaded;
    if(!loaded)return;
    // Reconnect only when the owner explicitly opted into persistence.
    w.remember=w.knownNetwork=true;
    std::memcpy(w.ssid,profile.ssid,sizeof w.ssid);
    Job j{};j.request=R::Join;j.remember=true;j.network=profile;
    w.hw.net=dispatch(j)?L::Joining:L::NoWifi;
    wipe(&j,sizeof j);
}
void networkLoop(port::World &w){
    // Metadata is opt-in with listening. A late answer only applies to
    // this exact play session and never masks an in-stream update.
    auto &dial=w.radio;
    const unsigned need=w.hw.online&&dial.status==port::Air::Playing&&
        (!dial.track.artist[0]||dial.feedExpiry)?dial.tag():0;
    if(needSong.load()!=need)needSong.store(need);
    Song reply{};
    if(musicMail&&xQueueReceive(musicMail,&reply,0)==pdTRUE&&reply.tag==need&&
       dial.updateTrack(need,reply.track,w.now,true))w.dirty=true;
    if(clockSet){
        auto epoch=std::time(nullptr);
        if(epoch>=minEpoch)w.hw.epoch=epoch;
    }
    Reply result{};
    if(mail && xQueueReceive(mail,&result,0)==pdTRUE && result.serial==current){
        w.hw.net=result.state;w.hw.online=result.linked;
        w.hw.savedWifi=result.saved;
        if(result.state==L::NoWifi&&!result.saved)w.knownNetwork=false;
        w.hw.weather=result.weather;
        const bool localTime=w.hw.weather.havePlace &&
            (!std::strcmp(w.hw.weather.place,port::homeCity)||!std::strcmp(w.hw.weather.place,"Stanford, CA"));
        if(switchAfterSync && result.linked && w.hw.epoch>=minEpoch &&
           (localTime || result.weather.ready)){
            // A failed connection must not erase a manually set clock.
            // A new manual setting made during a slow request takes priority.
            if(w.manualAt==previousManual){w.autoZone=true;w.manualAt=-1;}
            switchAfterSync=false;
        }
        if(result.storageError)w.message("Wi-Fi storage failed. Retry Forget.");
        if(clearing&&result.state==L::Off){
            clearing=false;
            if(!result.storageError)w.message("Offline. Wi-Fi erased.");
        }
        if(result.linked && w.knownNetwork && w.page!=port::Page::ConfirmNetwork)
            w.remember=result.saved;
        w.dirty=true;
    }
    if(w.hw.epoch>=minEpoch)w.hw.weather.offsetSeconds=w.automaticOffset();
    const R r=w.request;
    if(r!=R::Join&&r!=R::CampusJoin&&r!=R::Place&&r!=R::Accept&&r!=R::Refresh&&r!=R::Forget)return;
    w.request=R::None;
    if(clearing){w.message("Forgetting Wi-Fi");return;}
    Job j{};j.request=r;
    if(r==R::Join||r==R::CampusJoin){
        if(w.now<connectionTried){w.message("Please wait before retrying");return;}
        if(r==R::CampusJoin){
            if(!w.hw.station[0]){w.message("Wi-Fi address unavailable");return;}
            // Campus registration changes the network only. A new
            // connection uses the same Palo Alto default as personal Wi-Fi.
            w.remember=w.rememberCampus;w.knownNetwork=false;
            std::memset(w.ssid,0,sizeof w.ssid);std::strcpy(w.ssid,"Stanford");
            wipe(w.password,sizeof w.password);
            j.network.version=2;
            j.request=R::Join;
        }
        std::memcpy(j.network.ssid,w.ssid,sizeof w.ssid);
        std::memcpy(j.network.password,w.password,sizeof w.password);
        if(r==R::Join && !j.network.password[0] && !w.knownNetwork){w.keyboard(port::Input::Password);return;}
        wipe(w.password,sizeof w.password);j.remember=w.remember;w.knownNetwork=true;
        w.hw.net=L::Joining;
        connectionTried=w.now+3000;
    }else if(r==R::Forget){
        w.hw.weather={};w.hw.online=false;w.hw.net=L::Off;
        nextRefresh=connectionTried=0;clearing=true;
        w.message("Forgetting Wi-Fi");
    }else if(!w.hw.online){w.message("Connect Wi-Fi first");return;}
    else if(r==R::Place){
        std::memcpy(j.name,w.city,sizeof w.city);
        w.hw.net=L::Geocoding;
    }else if(r==R::Refresh){
        if(w.now<nextRefresh){w.message("Please wait before refreshing");return;}
        nextRefresh=w.now+30000;w.hw.net=L::Fetching;
    }
    if(r==R::Join || r==R::CampusJoin || r==R::Forget || r==R::Accept){
        switchAfterSync=(r==R::CampusJoin || r==R::Accept || (r==R::Join&&w.autoZone));
        previousManual=w.manualAt;
    }
    if(!dispatch(j)){switchAfterSync=false;clearing=false;w.hw.net=L::NoWifi;w.message("Network unavailable");}
    wipe(&j,sizeof j);
    w.dirty=true;
}
}
