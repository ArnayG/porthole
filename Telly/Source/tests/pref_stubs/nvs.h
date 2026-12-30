#pragma once
// Native-only NVS fault injection. The ESP32 and QEMU compile against IDF.
#include <cstddef>
#include <cstdint>
using nvs_handle_t=unsigned;
constexpr int ESP_OK=0, ESP_ERR_NVS_NOT_FOUND=1, NVS_READWRITE=2;
int nvs_open(const char*,int,nvs_handle_t*);
int nvs_get_u8(nvs_handle_t,const char*,uint8_t*);
int nvs_set_u8(nvs_handle_t,const char*,uint8_t);
int nvs_get_u64(nvs_handle_t,const char*,uint64_t*);
int nvs_set_u64(nvs_handle_t,const char*,uint64_t);
int nvs_erase_key(nvs_handle_t,const char*);
int nvs_commit(nvs_handle_t);
inline int nvs_get_blob(nvs_handle_t,const char*,void*,size_t*){return ESP_ERR_NVS_NOT_FOUND;}
inline int nvs_set_blob(nvs_handle_t,const char*,const void*,size_t){return ESP_OK;}
