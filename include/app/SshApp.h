#pragma once
#include "core/InputManager.h"

namespace SshApp {
bool onInput(const InputEvent& event); // true when returning to the application menu
void leave();
void draw();
}
