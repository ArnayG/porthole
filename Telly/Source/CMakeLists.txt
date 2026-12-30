cmake_minimum_required(VERSION 3.16)
set(IDF_TARGET esp32s3)
set(PROJECT_VER "1.8.0")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
idf_build_set_property(MINIMAL_BUILD ON)
project(willow)

# Leave the real-time renderer, mixer, codec, DSP, SPI and inference loops
# optimized for speed. Setup, storage and HTTP plumbing favor flash size.
if(NOT BOOTLOADER_BUILD)
    foreach(part esp_http_client nvs_flash esp_netif json esp_event esp_partition esp-tls esp_wifi wpa_supplicant http_parser tcp_transport vfs pthread esp_vfs_console)
        idf_component_get_property(lib ${part} COMPONENT_LIB)
        target_compile_options(${lib} PRIVATE -Os)
    endforeach()
endif()
