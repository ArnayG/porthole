#pragma once
#include "world.hpp"
namespace board {
void initRadioVoice();
void startVoice();
bool voiceReady();
bool voiceFailed();
port::Command recognize(const int16_t *data,int n,bool overrideWake);
bool awaitingCommand();
void clearRecognition();
void configureWake(int sensitivity);
}

