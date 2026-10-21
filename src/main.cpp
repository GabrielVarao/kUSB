
#include <Arduino.h>

#include "board_config.h"
#include "safety_controller.h"

using namespace kusb;

static uint32_t lastHeartbeat = 0;

static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000;

static String commandBuffer;

void printStatus() {
    Serial.print("[kUSB] STATE: ");
    Serial.println(safety::getStateName());

    Serial.print("[kUSB] EXECUTION AUTHORIZED: ");
    Serial.println(
        safety::canSendHid() ? "YES (SIMULATION)" : "NO"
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
    Serial.println("WiFi: DISABLED");
    Serial.println("Autorun: DISABLED");
    Serial.println("--------------------------------");

    printStatus();
}

void processCommand(String command) {
    command.trim();
    command.toUpperCase();

    if (command == "STATUS") {
        printStatus();
    }
    else if (command == "ARM") {
        bool result = safety::arm();

        Serial.println(
            result ? "[OK] ARMED" : "[DENIED] ARM"
        );
    }
    else if (command == "START") {
        bool result = safety::startExecution();

        Serial.println(
            result ? "[OK] RUNNING (SIMULATION)"
                   : "[DENIED] START"
        );
    }
    else if (command == "FINISH") {
        bool result = safety::finishExecution();

        Serial.println(
            result ? "[OK] FINISHED"
                   : "[DENIED] FINISH"
        );
    }
    else if (command == "STOP") {
        safety::stop();
        Serial.println("[OK] STOPPED");
    }
    else if (command == "DISARM") {
        safety::disarm();
        Serial.println("[OK] DISARMED");
    }
    else if (command == "RESET") {
        bool result = safety::resetError();

        Serial.println(
            result ? "[OK] ERROR RESET"
                   : "[DENIED] RESET"
        );
    }
    else if (command == "HELP") {
        Serial.println(
            "Commands: STATUS, ARM, START, "
            "FINISH, STOP, DISARM, RESET"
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
            if (commandBuffer.length() > 0) {
                processCommand(commandBuffer);
                commandBuffer = "";
            }
        }
        else if (c >= 32 && c <= 126) {
            if (commandBuffer.length() < 40) {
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
