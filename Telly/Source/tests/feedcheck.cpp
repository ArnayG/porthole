// Optional host-only confirmation of the firmware's metadata parser.
// Give it a zero-based station ID and pipe in a JSON object (never audio).
// Exit 0 means both labels were present. No payload or names are logged.
#include "weather.hpp"
#include <cstdio>
#include <ctime>
#include <cstdlib>
int main(int argc,char **argv){
    if(argc!=2)return 2;
    char *end=nullptr;
    long id=std::strtol(argv[1],&end,10);
    if(!*argv[1]||*end||id<0||id>=port::stationCount)return 2;
    char data[sky::responseLimit+1]{};
    const size_t length=std::fread(data,1,sizeof data,stdin);
    port::Track result;
    if(std::ferror(stdin)||!sky::songInfo(unsigned(id),data,length,std::time(nullptr),result))return 3;
    if(!result.present()||!result.artist[0])return 4;
    std::printf("Preset %02ld OK, %zu bytes of JSON, both fields parsed\n",id+1,length);
}
