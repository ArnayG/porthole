#pragma once
#include "world.hpp"
namespace board {
bool initPreferences(port::World &w);
void updatePreferences(port::World &w);
bool setWrapped(bool show);
}
