#pragma once
#include "world.hpp"
namespace board {
void radioLoop(port::World &world);
bool radioSlice(int16_t *out);
}
