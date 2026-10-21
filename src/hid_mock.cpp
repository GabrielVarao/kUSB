#include <Arduino.h>
#include "hid_mock.h"
#include "safety_controller.h"

namespace kusb {
namespace hid_mock {

void releaseAll() {
    Serial.println("[MOCK HID] RELEASE_ALL");
}

void initialize() {
    safety::setReleaseKeysCallback(releaseAll);
    Serial.println("[MOCK HID] INITIALIZED");
}

bool sendText(const String& text) {
    if (!safety::canSendHid()) {
        Serial.println(
            "[MOCK HID] DENIED"
        );
        return false;
    }

    if (text.isEmpty()) {
        Serial.println("[MOCK HID] ERROR: Empty text");
        return false;
    }

    Serial.print("[MOCK HID] TEXT: ");
    Serial.println(text);

    return true;
}

bool sendEnter() {
    if (!safety::canSendHid()) {
        Serial.println("[MOCK HID] DENIED");
        return false;
    }

    Serial.println("[MOCK HID] KEY: ENTER");
    return true;
}

}
}