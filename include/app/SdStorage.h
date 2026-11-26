#pragma once
#include "core/InputManager.h"
namespace SdStorage {
void begin(bool irOnly = false);
void end();
void update();
void draw();
enum class Exit { None, Menu, Home };
Exit onInput(const InputEvent& event);
}
