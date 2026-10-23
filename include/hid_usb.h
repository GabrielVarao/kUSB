
#pragma once

#include <Arduino.h>

namespace kusb {
namespace hid_usb {

// Hardware activation remains locked until
// physical authorization is implemented.
bool initialize();

// Write one printable ASCII character.
bool writeCharacter(char character);

// Send the Enter key.
bool sendEnter();

// Release all pressed keyboard keys.
void releaseAll();

// True only if USB HID was initialized.
bool isInitialized();

// Print backend information without activating USB.
void printStatus();

}
}
