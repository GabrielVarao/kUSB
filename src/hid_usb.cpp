
#include <Arduino.h>

#include "hid_usb.h"
#include "safety_controller.h"

#if defined(KUSB_ENABLE_REAL_HID) && !defined(KUSB_WOKWI)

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
keymap::Layout currentLayout = keymap::Layout::US;

// Convert a modifier bitmask to USB HID modifier usage codes.
void pressModifiers(uint8_t mask) {
    for (uint8_t bit = 0; bit < 8; ++bit) {
        if (mask & (1u << bit)) keyboard.pressRaw(uint8_t(0xE0 + bit));
    }
}

bool sendStroke(const keymap::Stroke& stroke) {
    if (!stroke.usage) return false;
    pressModifiers(stroke.modifiers);
    if (keyboard.pressRaw(stroke.usage) != 1) {
        keyboard.releaseAll();
        return false;
    }
    // Polling hosts need to observe a key-down before key-up.
    delay(8);
    keyboard.releaseAll();
    return true;
}



}

bool initialize() {
    if (initialized) {
        return true;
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

    if (value < 32 || value > 126) return false;

    keymap::Stroke stroke;
    if (!keymap::asciiStroke(character, currentLayout, stroke)) return false;
    if (!sendStroke(stroke)) return false;

    if (stroke.deadKey) {
        // On CH, ^, ` and ~ are dead accents. Space commits the accent.
        // This remains bounded to one additional 8-ms key press.
        keymap::Stroke space;
        if (!keymap::asciiStroke(' ', currentLayout, space)) return false;
        return sendStroke(space);
    }
    return true;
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

bool pressNamedKey(const String& name, uint8_t modifiers) {
    if (!initialized || !safety::canSendHid()) return false;
    keymap::Stroke stroke;
    if (!keymap::namedStroke(name, currentLayout, stroke)) return false;
    pressModifiers(modifiers | stroke.modifiers);
    if (keyboard.pressRaw(stroke.usage) != 1) {
        keyboard.releaseAll();
        return false;
    }
    // Key remains held until next executor update or STOP.
    return true;
}

bool setLayout(keymap::Layout layout) {
    if (!initialized || !safety::canSendHid()) return false;
    currentLayout = layout;
    return true;
}

const char* layoutName() { return keymap::layoutName(currentLayout); }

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

    Serial.println("[USB HID] ACTIVATION: HW-04 OPT-IN");
    Serial.println("[USB HID] EXECUTION: SAFETY GATED");
}

}
}

#else

// Normal and Wokwi firmware do not construct a USB keyboard descriptor.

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
bool pressNamedKey(const String&, uint8_t) { return false; }
bool setLayout(keymap::Layout) { return false; }
const char* layoutName() { return "US"; }

void releaseAll() {}

void printStatus() {
#ifdef KUSB_WOKWI
    Serial.println("[USB HID] WOKWI: MOCK MODE");
#else
    Serial.println("[USB HID] ACTIVATION LOCKED (BUILD FLAG OFF)");
#endif
}

}
}

#endif
