#pragma once
#include "board.hpp"

namespace board {
void silenceAmp();
bool initSpeaker();
void soundLoop(port::World& w);
}
