idf_component_register(
    SRCS "main.cpp" "display.cpp" "touch.cpp" "audio.cpp" "bluetooth.cpp" "usb_config.c"
         "../../core/world.cpp" "../../core/games.cpp" "../../core/paint.cpp" "../../core/render.cpp"
    INCLUDE_DIRS "." "../../core"
    PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_i2s esp_driver_spi
                  esp_driver_ledc esp_timer esp_psram bt esp_hw_support
                  spi_flash espressif__tinyusb
    EMBED_FILES "atlas.bin"
)
# Pull the override from libmain before the linker reaches TinyUSB.
target_link_options(${COMPONENT_LIB} INTERFACE
                    "-Wl,-u,__wrap_tud_descriptor_configuration_cb"
                    "-Wl,--wrap=tud_descriptor_configuration_cb")
