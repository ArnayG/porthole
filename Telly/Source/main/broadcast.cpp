#include "broadcast.hpp"
#include "stream_audio.hpp"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#include <cstdlib>
#include <new>
#include <strings.h>

namespace board {
namespace {
using port::Air;
using namespace broadcast;
std::atomic<Pipe*> queue{nullptr};
std::atomic<unsigned> wanted{0},report{0},playing{0};
std::atomic<int> meter{0};
TaskHandle_t worker=nullptr;
void status(unsigned tag,Air value){report.store((tag<<3)|unsigned(value));}

struct Client {
    esp_http_client_handle_t handle=nullptr;
    bool mp3=false,invalid=false;
    int interval=0;
    ~Client(){if(handle)esp_http_client_cleanup(handle);}
    static esp_err_t event(esp_http_client_event_t *e){
        if(e->event_id!=HTTP_EVENT_ON_HEADER || !e->header_key || !e->header_value)return ESP_OK;
        auto &c=*static_cast<Client*>(e->user_data);
        if(!strcasecmp(e->header_key,"Content-Type")){
            c.mp3=!strncasecmp(e->header_value,"audio/mpeg",10) ||
                  !strncasecmp(e->header_value,"audio/mp3",9);
        }else if(!strcasecmp(e->header_key,"icy-metaint")){
            char *end=nullptr;
            long n=std::strtol(e->header_value,&end,10);
            if(end==e->header_value||*end||n<0||n>1<<24)c.invalid=true;
            else c.interval=int(n);
        }
        return ESP_OK;
    }
    bool connect(const char *url){
        esp_http_client_config_t config{};
        config.url=url;
        config.transport_type=HTTP_TRANSPORT_OVER_SSL;
        config.crt_bundle_attach=esp_crt_bundle_attach;
        config.disable_auto_redirect=true;
        config.timeout_ms=6000;
        config.buffer_size=2048;
        config.user_agent="PineRadio/1";
        config.user_data=this;
        config.event_handler=event;
        handle=esp_http_client_init(&config);
        if(!handle)return false;
        if(esp_http_client_set_header(handle,"Icy-MetaData","1")!=ESP_OK||
           esp_http_client_set_header(handle,"Accept","audio/mpeg")!=ESP_OK||
           esp_http_client_open(handle,0)!=ESP_OK)return false;
        if(esp_http_client_fetch_headers(handle)<0||
           esp_http_client_get_status_code(handle)!=200||!mp3||invalid)return false;
        esp_http_client_set_timeout_ms(handle,3600);
        return true;
    }
    int read(uint8_t *buf,int size){return esp_http_client_read(handle,reinterpret_cast<char*>(buf),size);}
};

bool listen(unsigned tag,Stream *decoder,bool alternate){
    unsigned n=tag&port::stationMask;
    if(n>=port::stationCount)return false;
    Client connection;
    char url[96];
    if(!connection.connect(port::stations[n].address(alternate,url))||wanted!=tag||
       !decoder->icy.configure(connection.interval))return false;
    status(tag,Air::Buffering);
    auto *fifo=queue.load();
    unsigned sent=0;
    auto output=[&](const Packet &p){
        while(wanted==tag){
            if(fifo->offer(p)){
                if(decoder->announce&&fifo->titles.post(tag,fifo->in.load(),decoder->current))
                    decoder->announce=false;
                ++sent;return true;
            }
            vTaskDelay(pdMS_TO_TICKS(16));
        }
        return false;
    };
    uint8_t buf[1024];
    while(wanted==tag){
        int count=connection.read(buf,sizeof buf);
        if(count<=0||!decoder->feed(buf,count,output))break;
        // Keep display, touch and watchdog tasks responsive during prefill.
        vTaskDelay(1);
    }
    return sent>=6000;
}

void receive(void *memory){
    for(;;){
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        // Coalesce a run of quick swipes before starting a TLS handshake.
        // The mixer already dropped the previous session synchronously.
        while(wanted.load()&&ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(195))){}
        const unsigned tag=wanted.load();
        if(!tag)continue;
        for(int attempt=0;wanted==tag;){
            if(attempt){
                status(tag,Air::Retry);
                if(ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(1300*attempt)))break;
                if(wanted!=tag)break;
            }else status(tag,Air::Dialing);
            Stream *decoder=new(memory)Stream(tag);
            bool sustained=listen(tag,decoder,attempt==1);
            decoder->~Stream();
            if(wanted!=tag)break;
            if(sustained)attempt=0;
            if(++attempt>=3){status(tag,Air::Failed);break;}
        }
    }
}
// Allocated once on first use. The decoder's large local synthesis scratch
// space lives on this PSRAM task's stack, never on the I2S or UI stack.
bool prepare(){
    if(worker)return true;
    constexpr uint32_t caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
    auto *packets=heap_caps_malloc(sizeof(Pipe),caps);
    auto *decoder=heap_caps_malloc(sizeof(Stream),caps);
    if(!packets||!decoder){heap_caps_free(packets);heap_caps_free(decoder);return false;}
    if(xTaskCreatePinnedToCoreWithCaps(receive,"pine-receiver",49152,decoder,3,&worker,0,caps)!=pdPASS){
        worker=nullptr;heap_caps_free(packets);heap_caps_free(decoder);return false;
    }
    queue.store(new(packets)Pipe{});
    return true;
}
}
void radioLoop(port::World &w){
    auto &r=w.radio;
    unsigned tag=r.tag();
    if(tag&&!prepare()){r.stop(Air::Failed);w.message("Radio needs more memory");tag=0;}
    if(tag!=wanted.load()){
        wanted.store(tag);if(worker)xTaskNotifyGive(worker);
    }
    auto *fifo=queue.load();
    if(fifo){
        port::Track change;
        if(fifo->titles.read(tag,fifo->out.load(),change)&&r.updateTrack(tag,change,w.now))
            w.dirty=true;
    }
    if(!tag)return;
    unsigned state=report.load();
    if((state>>3)!=tag)return;
    auto next=Air(state&7);
    if(next==Air::Failed){
        r.stop(Air::Failed);wanted=0;w.message("Station unavailable");return;
    }
    if(next==Air::Retry)r.forgetTrack();
    else if(playing.load()==tag)next=Air::Playing;
    if(next!=r.status){r.status=next;w.dirty=true;}
    r.level=meter;
}
// This consumer never allocates, blocks, calls the network or touches flash.
bool radioSlice(int16_t *out){
    auto *fifo=queue.load();
    if(!fifo)return false;
    unsigned tag=wanted.load();
    if(!fifo->pull(tag,out)||!tag||tag!=wanted.load()){
        playing=0;meter=0;return false;
    }
    int peak=0;
    for(int i=0;i<quantum;i++){int x=out[i];peak=port::max(peak,x<0?-x:x);}
    meter=port::max(meter.load()-3,port::min(96,peak/175));
    playing=tag;
    return true;
}
}
