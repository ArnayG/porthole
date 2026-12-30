"""Test-only radio and HTTP replacements. Never opens a socket or uses real credentials."""
import json

def patch(path):
    src=path.read_text()
    clock=1800000000
    city={"results":[{"name":"Frost","admin1":"North","country_code":"US","latitude":47.6,"longitude":-122.33}]}
    forecast={"current":{"time":clock,"temperature_2m":4.8,"weather_code":73},
              "daily":{"temperature_2m_max":[9],"temperature_2m_min":[-2]},"utc_offset_seconds":-28800,
              "hourly":{"time":[clock+i*3600 for i in range(-8,40)],
                        "temperature_2m":[4.7]*48,"weather_code":[3]*48}}
    flag='void forecast(){'
    assert src.count(flag)==1
    patch=r'''
bool rigRadio(){
    const bool campus=std::strcmp(profile.ssid,"Stanford")==0;
    if(!profile.valid()||campus!=profile.campus()||(campus&&profile.password[0]))return false;
    Profile open{};open.version=2;std::strcpy(open.ssid,"Unknown");
    if(open.valid())return false;
    open.version=1;if(open.valid())return false;
    static bool missing=true;
    if(campus && !loaded && missing){missing=false;return false;}
    address=true;lost=false;return true;
}
bool rigClock(){clockSet=true;return true;}
bool rigHttp(const char *url,Buffer &body){
    const char *bytes=nullptr;
    if(std::strstr(url,"https://geocoding-api.open-meteo.com/v1/search?name=Frost&"))bytes=R"JSON(__LOOKUP__)JSON";
    if(std::strstr(url,"https://api.open-meteo.com/v1/forecast?latitude=47.60&longitude=-122.33&"))bytes=R"JSON(__FORECAST__)JSON";
    if(std::strstr(url,"https://api.open-meteo.com/v1/forecast?latitude=37.42&longitude=-122.17&"))bytes=R"JSON(__FORECAST__)JSON";
    if(!std::strcmp(url,"https://somafm.com/songs/dronezone.json"))bytes=R"JSON({"id":"dronezone","songs":[{"date":"1799999910","title":"Tundra Lights","artist":"North Ferry"}]})JSON";
    if(!bytes || !body.data)return false;
    // Exercise the real HTTP response collector with fragmented callbacks.
    while(*bytes){
        esp_http_client_event_t e{};
        e.event_id=HTTP_EVENT_ON_DATA;e.data=const_cast<char*>(bytes);e.user_data=&body;
        e.data_len=port::min(19,std::strlen(bytes));
        if(collect(&e)!=ESP_OK)return false;
        bytes+=e.data_len;
    }
    return true;
}
'''
    patch=patch.replace("__LOOKUP__",json.dumps(city)).replace("__FORECAST__",json.dumps(forecast))
    src=src.replace("std::time(nullptr)",str(clock))
    # Keep all application logic, NVS and parsing intact.
    a,b=src.split(flag)
    b=b.replace("!connect()", "!rigRadio()").replace("!startTime()", "!rigClock()").replace("download(url,body)", "rigHttp(url,body)")
    assert 'profile.campus()?"time.stanford.edu":"pool.ntp.org"' in a
    assert "download(url,body)" not in b and b.count("rigHttp(url,body)")==3
    a=a.replace("bool connect(){","[[maybe_unused]] bool connect(){").replace("bool startTime(){","[[maybe_unused]] bool startTime(){").replace("bool download(","[[maybe_unused]] bool download(")
    path.write_text(a+patch+flag+b)
