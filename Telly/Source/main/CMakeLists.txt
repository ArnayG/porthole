idf_component_register(SRCS "main.cpp" "audio.cpp" "preferences.cpp" "broadcast.cpp" "track.cpp" "mp3_decoder.cpp" "net.cpp" "weather.cpp" "voice.cpp" "world.cpp" "pose.cpp" "paint.cpp" "display.cpp" "touch.cpp"
    EMBED_FILES "art.z" "words.bin" "test_input.bin" "interrupt.ima"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_ledc esp_driver_i2s
    esp_timer esp_rom esp_psram esp_hw_support spi_flash esp_wifi esp_event esp_netif
    esp_http_client nvs_flash mbedtls esp_partition lwip espressif__esp-sr json)

# Size-optimize setup, high-level animation math and control paths.
# Keep the per-pixel renderer, DSP and decoder at full speed.
set_source_files_properties(net.cpp preferences.cpp weather.cpp world.cpp main.cpp pose.cpp track.cpp
    PROPERTIES COMPILE_OPTIONS "-Os")
