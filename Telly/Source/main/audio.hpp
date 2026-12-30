#pragma once
#include "world.hpp"
namespace board {
void muteAmp();
bool initSound(port::World &w);
void soundLoop(port::World &w);
bool captureRunning();
void muteMicrophone(port::World &w);
}
