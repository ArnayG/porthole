#pragma once
#include "panel_math.hpp"
#include "slide.hpp"
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace board {
// LCDwiki ES3C35P / Hosyond B0H28X8SQ4, capacitive 3.5-inch S3.
constexpr auto amp=GPIO_NUM_1, button=GPIO_NUM_0;
constexpr auto selectPin=GPIO_NUM_10, sck=GPIO_NUM_12, d0=GPIO_NUM_11,
               d1=GPIO_NUM_13, d2=GPIO_NUM_14, d3=GPIO_NUM_9, bl=GPIO_NUM_41;
constexpr auto data=GPIO_NUM_38, scl=GPIO_NUM_39, touchReset=GPIO_NUM_48, irq=GPIO_NUM_47;
constexpr auto mclk=GPIO_NUM_17, bclk=GPIO_NUM_18, ws=GPIO_NUM_21, out=GPIO_NUM_15, micData=GPIO_NUM_16;
constexpr uint8_t stTouch=0x55, es8311=0x18;
inline void wait(int ms){vTaskDelay(pdMS_TO_TICKS(ms));}
esp_err_t displayInit();
esp_err_t show(const uint16_t *frame,bool flipped,const uint16_t *prior=nullptr,port::Slide slide={});
void backlight(int level);
void errorDisplay();
esp_err_t busInit();
esp_err_t i2cDevice(uint8_t address,i2c_master_dev_handle_t *device);
bool startTouch();
void pollTouch(port::World& world);
}
