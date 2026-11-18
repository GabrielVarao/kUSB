#pragma once

#include <Arduino.h>
#include "keymap.h"

namespace kusb {
namespace hid_transport {

// Initializes either the Wokwi/normal-build mock, or the real USB device.
// In real-HID builds, USB is started only here, after HID registration.
void initialize();

bool ready();
bool usesCharacterStream();
const char* modeName();

bool sendText(const String& text);
bool writeCharacter(char character);
bool sendEnter();
// Raw keypress is held until releaseAll(), so executor can release it
// on a later loop tick and remain responsive to STOP.
bool pressNamedKey(const String& name, uint8_t modifiers);
bool setLayout(keymap::Layout layout);
const char* layoutName();

// This operation must work even after DISARM / ERROR.
void releaseAll();

}
}
