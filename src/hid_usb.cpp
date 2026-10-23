
#include <Arduino.h>

#include "hid_usb.h"
#include "safety_controller.h"

#if !defined(KUSB_WOKWI)

#include <USB.h>
#include <USBHIDKeyboard.h>

#if !defined(ARDUINO_USB_MODE) || ARDUINO_USB_MODE != 0
#error "kUSB HID requires TinyUSB OTG mode (ARDUINO_USB_MODE=0)"
#endif

namespace kusb {
namespace hid_usb {

namespace {

USBHIDKeyboard keyboard;

bool initialized = false;

// Compile-only milestone.
//
// Do not change this until a physical authorization
// mechanism and hardware test procedure are ready.
constexpr bool HARDWARE_ACTIVATION_ALLOWED = false;

}

bool initialize() {
    if (initialized) {
        return true;
    }

    if (!HARDWARE_ACTIVATION_ALLOWED) {
        Serial.println(
            "[USB HID] ACTIVATION LOCKED"
        );
        return false;
    }

    // Register the keyboard interface before
    // starting the TinyUSB device stack.
    keyboard.begin();

    if (!USB.begin()) {
        Serial.println(
            "[USB HID] USB STACK INIT FAILED"
        );
        return false;
    }

    initialized = true;

    Serial.println(
        "[USB HID] USB STACK INITIALIZED"
    );

    return true;
}

bool isInitialized() {
    return initialized;
}

bool writeCharacter(char character) {
    if (!initialized) {
        return false;
    }

    // The existing Safety Controller must authorize
    // every keyboard operation.
    if (!safety::canSendHid()) {
        return false;
    }

    const unsigned char value =
        static_cast<unsigned char>(character);

    // Start with printable 7-bit ASCII only.
    // UTF-8 and keyboard-layout handling come later.
    if (value < 32 || value > 126) {
        return false;
    }

    return keyboard.write(value) == 1;
}

bool sendEnter() {
    if (!initialized) {
        return false;
    }

    if (!safety::canSendHid()) {
        return false;
    }

    return keyboard.write(KEY_RETURN) == 1;
}

void releaseAll() {
    if (!initialized) {
        return;
    }

    // Releasing keys must remain possible
    // even after the device is disarmed.
    keyboard.releaseAll();
}

void printStatus() {
    Serial.println(
        "[USB HID] BACKEND: ESP32-S3 NATIVE USB"
    );

    Serial.println(
        "[USB HID] ACTIVATION: LOCKED"
    );

    Serial.println(
        "[USB HID] EXECUTION: NOT CONNECTED"
    );
}

}
}

#else

// Wokwi does not use the physical USB HID backend.

namespace kusb {
namespace hid_usb {

bool initialize() {
    return false;
}

bool isInitialized() {
    return false;
}

bool writeCharacter(char) {
    return false;
}

bool sendEnter() {
    return false;
}

void releaseAll() {}

void printStatus() {
    Serial.println(
        "[USB HID] WOKWI: MOCK MODE"
    );
}

}
}

#endif
