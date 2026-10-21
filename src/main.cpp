
#include <Arduino.h>
#include "board_config.h"

enum class SystemState {
    DISARMED,
    ARMED,
    RUNNING,
    ERROR
};

static SystemState currentState = SystemState::DISARMED;

static uint32_t lastHeartbeat = 0;
static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000;

void printSystemInfo() {
    Serial.println();
    Serial.println("================================");
    Serial.println("          kUSB SYSTEM           ");
    Serial.println("================================");

    Serial.printf(
        "Firmware: %s\n",
        kusb::board::FIRMWARE_VERSION
    );

    Serial.println("Board: ESP32-S3-WROOM-1-N16R8");

    Serial.printf(
        "Flash: %lu bytes\n",
        (unsigned long)ESP.getFlashChipSize()
    );

    Serial.printf(
        "PSRAM: %s\n",
        psramFound() ? "DETECTED" : "NOT DETECTED"
    );

    Serial.printf(
        "PSRAM Size: %lu bytes\n",
        (unsigned long)ESP.getPsramSize()
    );

    Serial.printf(
        "Free Heap: %lu bytes\n",
        (unsigned long)ESP.getFreeHeap()
    );

    Serial.println("--------------------------------");
    Serial.println("OLED: DISABLED");
    Serial.println("SD: DISABLED");
    Serial.println("USB HID: DISABLED");
    Serial.println("WiFi: DISABLED");
    Serial.println("Autorun: DISABLED");
    Serial.println("--------------------------------");
}

void setup() {
    Serial.begin(115200);
    delay(1500);

    currentState = SystemState::DISARMED;

    Serial.println("[kUSB] BOOTING");

    printSystemInfo();

    Serial.println("[kUSB] STATUS: DISARMED");
    Serial.println("[kUSB] SYSTEM READY");
}

void loop() {
    uint32_t now = millis();

    if (now - lastHeartbeat >= HEARTBEAT_INTERVAL_MS) {
        lastHeartbeat = now;

        if (currentState == SystemState::DISARMED) {
            Serial.println("[kUSB] HEARTBEAT: DISARMED");
        }
    }

    delay(10);
}
