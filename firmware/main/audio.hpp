#pragma once
#include "board.hpp"

namespace board {
void silenceAmp();
bool initSpeaker();
void soundLoop(port::World& w);
bool acceptingWifi();
bool writeWifi(const uint8_t *data,size_t len,unsigned *buffered);
bool clearWifi();
esp_err_t startWifi(port::Hardware &hw);
void stopWifi();
bool wifiClient();
}
