#pragma once
#include "board.hpp"
#include "link.hpp"

namespace board {
void silenceAmp();
bool initSpeaker();
void soundLoop(port::World& w);
esp_err_t startBluetooth(port::Hardware &hw,AudioLink &queue);
void stopBluetooth();
void pollBluetooth(port::Hardware &hw);
}
