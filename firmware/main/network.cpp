#include "audio.hpp"
#include "wifi_codes.hpp"
#include "bootloader_random.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "lwip/sockets.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace board {
namespace {
extern const unsigned char player[] asm("_binary_player_html_start");
constexpr char tag[]="local-player";
httpd_handle_t server=nullptr;
esp_netif_t *ap=nullptr;
bool prepared=false, started=false;
// ESP HTTPD dispatches handlers serially in one task. No microphone, credentials,
// file names or flash operations are exposed over HTTP.
uint8_t packet[8192];

bool matches(httpd_req_t* request,const char* name,const char *expected){
    char b[72];
    return httpd_req_get_hdr_value_str(request,name,b,sizeof b)==ESP_OK && strcmp(b,expected)==0;
}
bool ourHost(httpd_req_t* request){
    return matches(request,"Host","192.168.4.1") || matches(request,"Host","192.168.4.1:80");
}
esp_err_t reject(httpd_req_t* r,const char* why){
    httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,why);
    return ESP_FAIL; // close even if unread data remains on the socket
}
void paceReply(httpd_req_t *r, int immediate){
    // HTTPD writes the initial page headers in many fragments. Let TCP combine
    // them. Only the small per-block acknowledgements need low latency.
    const int fd=httpd_req_to_sockfd(r);
    if(setsockopt(fd,IPPROTO_TCP,TCP_NODELAY,&immediate,sizeof immediate)<0)
        ESP_LOGW(tag,"TCP_NODELAY unavailable");
}
esp_err_t page(httpd_req_t* request){
    if(!ourHost(request))return reject(request,"Open http://192.168.4.1");
    paceReply(request,0);
    httpd_resp_set_hdr(request,"Cache-Control","no-store");
    httpd_resp_set_hdr(request,"Content-Security-Policy",
        "default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'");
    httpd_resp_set_type(request,"text/html; charset=utf-8");
    return httpd_resp_sendstr(request,reinterpret_cast<const char*>(player));
}
esp_err_t command(httpd_req_t* r){
    if(!acceptingWifi()||!ourHost(r)||!matches(r,"X-Porthole","1")||
       !matches(r,"Content-Type","application/octet-stream"))return reject(r,"Invalid request");
    if(httpd_req_get_hdr_value_len(r,"Origin") && !matches(r,"Origin","http://192.168.4.1"))
        return reject(r,"Invalid origin");
    const size_t len=r->content_len;
    bool stop=!strcmp(r->uri,"/stop");
    unsigned queued=0;
    if(stop){
        if(len || !clearWifi())return reject(r,"Could not reset player");
    }else{
        if(!len || len>sizeof packet || (len&1))return reject(r,"Bad PCM block");
        size_t received=0;
        while(received<len && acceptingWifi()){
            int part=httpd_req_recv(r,reinterpret_cast<char*>(packet)+received,len-received);
            if(part<=0)return ESP_FAIL;
            received+=part;
        }
        if(received!=len || !writeWifi(packet,len,&queued))return reject(r,"Player busy");
    }
    char b[12];
    snprintf(b,sizeof b,"%u",queued);
    paceReply(r,1);
    httpd_resp_set_type(r,"text/plain");
    return httpd_resp_sendstr(r,b);
}
esp_err_t prepare(){
    // The player never joins another network. Use the default private ESP AP subnet.
    ESP_RETURN_ON_ERROR(esp_netif_init(),tag,"network stack");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(),tag,"events");
    ap=esp_netif_create_default_wifi_ap();
    if(!ap)return ESP_ERR_NO_MEM;
    wifi_init_config_t config=WIFI_INIT_CONFIG_DEFAULT();
    config.nvs_enable=0;
    ESP_RETURN_ON_ERROR(esp_wifi_init(&config),tag,"Wi-Fi");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM),tag,"volatile config");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_AP),tag,"AP");
    prepared=true;
    return ESP_OK;
}
esp_err_t serve(){
    httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();
    cfg.stack_size=6144;
    cfg.max_req_hdr_len=2048;
    cfg.max_open_sockets=4;cfg.lru_purge_enable=true;
    cfg.recv_wait_timeout=2;cfg.send_wait_timeout=2;
    cfg.core_id=0;cfg.task_priority=4;
    ESP_RETURN_ON_ERROR(httpd_start(&server,&cfg),tag,"httpd");
    for(const char* path:{"/","/chunk","/stop"}){
        httpd_uri_t uri{};
        uri.uri=path;uri.method=path[1]?HTTP_POST:HTTP_GET;uri.handler=path[1]?command:page;
        ESP_RETURN_ON_ERROR(httpd_register_uri_handler(server,&uri),tag,"handler");
    }
    return ESP_OK;
}
}
esp_err_t startWifi(port::Hardware &hw){
    // Collect entropy with the radio stopped. No internal ADC is in use.
    constexpr char letters[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static_assert(sizeof letters==33);
    bootloader_random_enable();
    // Rotate the network name too, so phones never try an obsolete saved key.
    snprintf(hw.ssid,sizeof hw.ssid,"Porthole-%04X",unsigned(esp_random()&0xffff));
    for(int i=0;i<10;i++)hw.key[i]=letters[esp_random()&31];
    bootloader_random_disable();
    hw.key[10]=0;
    if(!setupCodes(hw))ESP_LOGW(tag,"Using manual join instructions");
    if(!prepared)ESP_RETURN_ON_ERROR(prepare(),tag,"start AP");
    wifi_config_t config{};
    auto &a=config.ap;
    a.ssid_len=strlen(hw.ssid);memcpy(a.ssid,hw.ssid,a.ssid_len);
    memcpy(a.password,hw.key,strlen(hw.key));
    a.authmode=WIFI_AUTH_WPA2_PSK;a.channel=6;a.max_connection=1;
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_AP,&config),tag,"AP config");
    ESP_RETURN_ON_ERROR(esp_wifi_start(),tag,"radio on");
    started=true;
    auto error=serve();
    if(error!=ESP_OK)stopWifi();
    return error;
}
void stopWifi(){
    if(server){httpd_stop(server);server=nullptr;}
    if(started){esp_wifi_stop();started=false;}
}
bool wifiClient(){
    wifi_sta_list_t list{};
    return started && esp_wifi_ap_get_sta_list(&list)==ESP_OK && list.num>0;
}
}
