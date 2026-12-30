"""Offline header replay. Pass the Source directory and a local header table.
The six columns are status, type, bitrate, icy-metaint, address and location.
The HTTP client is replaced with a local stub. No connection can be made.
"""
from pathlib import Path
import tempfile,subprocess,sys,os
code=(Path(sys.argv[1])/'main/broadcast.cpp').read_text()
client=code[code.index("struct Client {"):code.index("bool listen(unsigned")]
pre=r"""
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <strings.h>
using esp_err_t=int;
constexpr int ESP_OK=0,HTTP_EVENT_ON_HEADER=1,HTTP_TRANSPORT_OVER_SSL=1;
constexpr int esp_crt_bundle_attach=1;
struct esp_http_client_event_t {int event_id;void *user_data;const char *header_key,*header_value;};
struct esp_http_client_config_t {
    const char *url,*user_agent;
    int transport_type,crt_bundle_attach,timeout_ms,buffer_size;
    bool disable_auto_redirect;
    void *user_data;
    esp_err_t (*event_handler)(esp_http_client_event_t*);
};
using esp_http_client_handle_t=esp_http_client_config_t*;
int statusCode=0;
const char *type=nullptr,*intervalSize=nullptr;
bool ask=false,mp3=false;
static esp_http_client_config_t copy;
static auto esp_http_client_init(esp_http_client_handle_t conf){
    assert(conf->disable_auto_redirect&&conf->crt_bundle_attach&&conf->transport_type==HTTP_TRANSPORT_OVER_SSL);
    assert(!strcmp(conf->user_agent,"PineRadio/1"));
    ask=mp3=false;copy=*conf;return &copy;
}
static void esp_http_client_cleanup(esp_http_client_handle_t){}
static int esp_http_client_set_header(esp_http_client_handle_t,const char*k,const char*v){
    if(!strcasecmp(k,"Icy-Metadata"))ask=!strcmp(v,"1");
    if(!strcasecmp(k,"Accept"))mp3=!strcmp(v,"audio/mpeg");
    return 0;
}
static int esp_http_client_open(esp_http_client_handle_t,int){assert(ask&&mp3);return 0;}
static int esp_http_client_fetch_headers(esp_http_client_handle_t c){
    esp_http_client_event_t e{HTTP_EVENT_ON_HEADER,c->user_data,"content-type",type};
    assert(!c->event_handler(&e));
    if(strcmp(intervalSize,"-")){
        e.header_key="IcY-MeTaInt";e.header_value=intervalSize;
        assert(!c->event_handler(&e));
    }
    return 0;
}
static int esp_http_client_get_status_code(esp_http_client_handle_t){return statusCode;}
static void esp_http_client_set_timeout_ms(esp_http_client_handle_t,int){}
static int esp_http_client_read(esp_http_client_handle_t,char*,int){std::abort();}
"""
post=r"""
int main(){
    int rows=0,ok=0,tagged=0;
    char mime[80],br[80],interval[80],url[160],redirect[80];
    while(std::scanf("%d%79s%79s%79s%159s%79s",&statusCode,mime,br,interval,url,redirect)==6){
        type=mime;intervalSize=interval;Client receiver;
        bool accepted=receiver.connect(url);
        assert(accepted==(rows!=3));++rows;
        if(accepted){
            ++ok;
            assert(receiver.interval==std::atoi(interval));
            tagged+=receiver.interval>0;
        }
    }
    assert(rows==83&&ok==82&&tagged==34);
    statusCode=200;type="audio/mpeg";
    for(auto s:{"-2","16777217","1024bad","bad",""}){
        intervalSize=s;Client receiver;assert(!receiver.connect("stub"));
    }
    intervalSize="1024";type="text/html";assert(!Client{}.connect("stub"));
    type="audio/mpeg";statusCode=302;assert(!Client{}.connect("stub"));
    std::printf("PASS %d responses, %d MP3 headers including %d ICY intervals. Rejected redirection, wrong MIME and malformed intervals.\n",rows,ok,tagged);
}
"""
with tempfile.TemporaryDirectory() as tmp:
    src=Path(tmp)/'headers.cpp'
    exe=src.with_suffix('')
    src.write_text('#include <initializer_list>\n'+pre+client+post)
    subprocess.run([os.getenv("CXX","c++"),"-std=c++17","-Wall","-Werror","-Wextra","-O2",str(src),"-o",str(exe)],check=True)
    with open(sys.argv[2],"rb") as table:subprocess.run([str(exe)],stdin=table,check=True)
