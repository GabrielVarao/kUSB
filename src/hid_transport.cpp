#include <Arduino.h>

#include "hid_transport.h"
#include "hid_mock.h"
#include "hid_usb.h"
#include "safety_controller.h"

namespace kusb {
namespace hid_transport {

namespace {
#if defined(KUSB_ENABLE_REAL_HID) && !defined(KUSB_WOKWI)
constexpr bool USE_REAL_HID = true;
#else
constexpr bool USE_REAL_HID = false;
#endif
}

void initialize() {
    if (USE_REAL_HID) {
        // No typing is possible without explicitly entering RUNNING.
        if (hid_usb::initialize()) {
            safety::setReleaseKeysCallback(hid_usb::releaseAll);
            Serial.println("[HID] TRANSPORT: USB HID");
        } else {
            Serial.println("[HID] ERROR: USB HID NOT READY");
        }
    } else {
        // The original simulation remains unchanged in normal/Wokwi builds.
        hid_mock::initialize();
        Serial.println("[HID] TRANSPORT: MOCK");
    }
}

bool ready() {
    return USE_REAL_HID ? hid_usb::isInitialized() : true;
}

bool usesCharacterStream() {
    return USE_REAL_HID;
}

const char* modeName() {
    return USE_REAL_HID ? "USB HID" : "MOCK";
}

bool writeCharacter(char character) {
    if (!safety::canSendHid()) return false;
    if (USE_REAL_HID) return hid_usb::writeCharacter(character);
    return hid_mock::sendText(String(character));
}

bool sendText(const String& text) {
    if (!safety::canSendHid()) return false;
    if (!USE_REAL_HID) return hid_mock::sendText(text);
    for (size_t i = 0; i < text.length(); ++i) {
        if (!safety::canSendHid() ||
            !hid_usb::writeCharacter(text[i])) {
            releaseAll();
            return false;
        }
    }
    return true;
}

bool pressNamedKey(const String& name, uint8_t modifiers) {
    if (!safety::canSendHid()) return false;
    if (USE_REAL_HID) return hid_usb::pressNamedKey(name, modifiers);
    Serial.printf("[MOCK HID] KEY: %s MODS=0x%02X\n",
                  name.c_str(), modifiers);
    return true;
}

bool setLayout(keymap::Layout layout) {
    if (!safety::canSendHid()) return false;
    if (USE_REAL_HID) return hid_usb::setLayout(layout);
    Serial.printf("[MOCK HID] LAYOUT: %s\n", keymap::layoutName(layout));
    return true;
}

const char* layoutName() {
    return USE_REAL_HID ? hid_usb::layoutName() : "US";
}

bool sendEnter() {
    if (!safety::canSendHid()) return false;
    return USE_REAL_HID ? hid_usb::sendEnter() : hid_mock::sendEnter();
}

void releaseAll() {
    if (USE_REAL_HID) hid_usb::releaseAll();
    else hid_mock::releaseAll();
}

}
}
