#pragma once

#include <Arduino.h>

namespace kusb {
namespace hid_mock {

void initialize();
bool sendText(const String& text);
bool sendEnter();
void releaseAll();

}
}