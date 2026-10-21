
#include <Arduino.h>

#include "board_config.h"
#include "safety_controller.h"
#include "hid_mock.h"

using namespace kusb;

static uint32_t lastHeartbeat = 0;
static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000;

static String commandBuffer;

void printStatus() {
    Serial.print("[kUSB] STATE: ");
    Serial.println(safety::getStateName());

    Serial.print("[kUSB] EXECUTION AUTHORIZED: ");
    Serial.println(
        safety::canSendHid()
            ? "YES (SIMULATION)"
            : "NO"
    );
}

void printSystemInfo() {
    Serial.println();
    Serial.println("================================");
    Serial.println("          kUSB SYSTEM           ");
    Serial.println("================================");

    Serial.printf(
        "Firmware: %s\n",
        board::FIRMWARE_VERSION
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

    Serial.println("--------------------------------");
    Serial.println("OLED: DISABLED");
    Serial.println("SD: DISABLED");
    Serial.println("USB HID: DISABLED");
    Serial.println("HID MOCK: ENABLED");
    Serial.println("WiFi: DISABLED");
    Serial.println("Autorun: DISABLED");
    Serial.println("--------------------------------");

    printStatus();
}

void processCommand(String command) {
    command.trim();

    String upper = command;
    upper.toUpperCase();

    if (upper == "STATUS") {
        printStatus();
        return;
    }
    else if (upper == "ARM") {
        Serial.println(
            safety::arm()
                ? "[OK] ARMED"
                : "[DENIED] ARM"
        );
    }
    else if (upper == "START") {
        Serial.println(
            safety::startExecution()
                ? "[OK] RUNNING (SIMULATION)"
                : "[DENIED] START"
        );
    }
    else if (upper == "FINISH") {
        Serial.println(
            safety::finishExecution()
                ? "[OK] FINISHED"
                : "[DENIED] FINISH"
        );
    }
    else if (upper == "STOP") {
        safety::stop();
        Serial.println("[OK] STOPPED");
    }
    else if (upper == "DISARM") {
        safety::disarm();
        Serial.println("[OK] DISARMED");
    }
    else if (upper == "ERROR") {
        safety::reportError();
        Serial.println("[OK] ERROR STATE");
    }
    else if (upper == "RESET") {
        Serial.println(
            safety::resetError()
                ? "[OK] ERROR RESET"
                : "[DENIED] RESET"
        );
    }
    else if (upper.startsWith("TYPE ")) {
        hid_mock::sendText(command.substring(5));
    }
    else if (upper == "TYPE") {
        Serial.println("[ERROR] TEXT REQUIRED");
    }
    else if (upper == "HELP") {
        Serial.println(
            "STATUS, ARM, START, FINISH, STOP, "
            "DISARM, ERROR, RESET, TYPE <text>"
        );
    }
    else {
        Serial.println("[ERROR] UNKNOWN COMMAND");
    }

    printStatus();
}

void updateSerialConsole() {
    while (Serial.available() > 0) {
        char c = static_cast<char>(Serial.read());

        if (c == '\n' || c == '\r') {
            if (!commandBuffer.isEmpty()) {
                processCommand(commandBuffer);
                commandBuffer = "";
            }
        }
        else if (c >= 32 && c <= 126) {
            if (commandBuffer.length() < 120) {
                commandBuffer += c;
            }
            else {
                commandBuffer = "";
                Serial.println("[ERROR] COMMAND TOO LONG");
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1500);

    hid_mock::initialize();
    safety::initialize();

    Serial.println("[kUSB] BOOTING");
    printSystemInfo();

    Serial.println("[kUSB] SYSTEM READY");
    Serial.println("[kUSB] Type HELP for commands");
}

void loop() {
    updateSerialConsole();

    uint32_t now = millis();

    if (now - lastHeartbeat >= HEARTBEAT_INTERVAL_MS) {
        lastHeartbeat = now;

        Serial.print("[kUSB] HEARTBEAT: ");
        Serial.println(safety::getStateName());
    }

    delay(10);
}
