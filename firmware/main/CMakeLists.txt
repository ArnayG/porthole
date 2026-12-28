idf_component_register(
    SRCS "main.cpp" "display.cpp" "touch.cpp" "audio.cpp" "network.cpp" "qr/qrcodegen.c"
         "../../core/world.cpp" "../../core/games.cpp" "../../core/paint.cpp" "../../core/render.cpp"
    INCLUDE_DIRS "." "../../core"
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_i2s esp_driver_spi
                  esp_driver_ledc esp_timer esp_psram esp_wifi esp_netif esp_http_server
                  esp_event spi_flash bootloader_support lwip espressif__tinyusb
    EMBED_FILES "atlas.bin"
    EMBED_TXTFILES "player.html"
)
