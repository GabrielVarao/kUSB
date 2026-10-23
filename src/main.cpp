
#include <Arduino.h>

#include "board_config.h"
#include "safety_controller.h"
#include "hid_mock.h"
#include "duck_parser.h"
#include "script_executor.h"
#include "sd_storage.h"
#include "script_manager.h"
#include "web_ui.h"
#include "status_led.h"
#include "oled_status.h"
#include "hid_usb.h"

using namespace kusb;

static String commandBuffer;
static uint32_t lastHeartbeat = 0;

static constexpr uint32_t HEARTBEAT_MS = 5000;

void printStatus() {
    Serial.print("[kUSB] STATE: ");
    Serial.println(safety::getStateName());

    Serial.print("[kUSB] EXECUTION AUTHORIZED: ");
    Serial.println(
        safety::canSendHid()
            ? "YES (SIMULATION)"
            : "NO"
    );

    Serial.print("[kUSB] SCRIPT ACTIVE: ");
    Serial.println(
        script_executor::isActive() ? "YES" : "NO"
    );

    sd_storage::printStatus();
}

void printSystemInfo() {
    Serial.println();
    Serial.println("================================");
    Serial.println("          kUSB SYSTEM");
    Serial.println("================================");

    Serial.printf(
        "Firmware: %s\n",
        board::FIRMWARE_VERSION
    );

    Serial.printf(
        "Flash: %lu bytes\n",
        (unsigned long)ESP.getFlashChipSize()
    );

    Serial.printf(
        "PSRAM: %s\n",
        psramFound() ? "DETECTED" : "NOT DETECTED"
    );

    Serial.println("--------------------------------");
    #ifdef KUSB_WOKWI
        Serial.println("OLED: MOCK ENABLED");
        Serial.println("WiFi: WOKWI SIMULATION ENABLED");
    #else  
        Serial.println("OLED: SPI HARDWARE PENDING");
        Serial.println("WiFi: DISABLED");
    #endif
    Serial.println("USB HID: DISABLED");
    Serial.println("HID MOCK: ENABLED");
    Serial.println("Autorun: DISABLED");
    Serial.println("--------------------------------");
}

void testParser(
    const String& input,
    uint32_t lineNumber = 1
) {
    duck_parser::Command parsed;
    String error;

    bool valid = duck_parser::parseLine(
        input,
        lineNumber,
        parsed,
        error
    );

    if (!valid) {
        Serial.printf(
            "[PARSER] ERROR line %lu: %s\n",
            (unsigned long)lineNumber,
            error.c_str()
        );
        return;
    }

    Serial.printf(
        "[PARSER] OK line %lu: %s\n",
        (unsigned long)lineNumber,
        duck_parser::typeName(parsed.type)
    );

    if (
        parsed.type == duck_parser::CommandType::STRING ||
        parsed.type == duck_parser::CommandType::STRINGLN
    ) {
        Serial.print("[PARSER] TEXT: ");
        Serial.println(parsed.text);
    }

    if (
        parsed.type == duck_parser::CommandType::DELAY ||
        parsed.type == duck_parser::CommandType::DEFAULT_DELAY
    ) {
        Serial.printf(
            "[PARSER] DELAY: %lu ms\n",
            (unsigned long)parsed.delayMs
        );
    }
}

void testDemoScript() {
    const char* lines[] = {
        "REM kUSB test script",
        "DEFAULT_DELAY 100",
        "STRING Hello kUSB",
        "DELAY 500",
        "ENTER",
        "INVALID_COMMAND"
    };

    Serial.println("[PARSER] TEST SCRIPT START");

    constexpr size_t count =
        sizeof(lines) / sizeof(lines[0]);

    for (size_t i = 0; i < count; i++) {
        testParser(lines[i], i + 1);
    }

    Serial.println("[PARSER] TEST SCRIPT END");
}

void processCommand(String command) {
    command.trim();

    if (command.isEmpty()) {
        return;
    }

    String upper = command;
    upper.toUpperCase();

    if (upper == "STATUS") {
        printStatus();
        return;
    }

    if (upper == "ARM") {
        Serial.println(
            safety::arm()
                ? "[OK] ARMED"
                : "[DENIED] ARM"
        );
    }
    else if (
        upper == "STOP" ||
        upper == "DISARM"
    ) {
        script_executor::abort();
        safety::stop();

        Serial.println(
            "[OK] STOPPED / DISARMED"
        );
    }
    else if (upper == "ERROR") {
        script_executor::abort();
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
    else if (upper.startsWith("PARSE ")) {
        testParser(command.substring(6));
    }
    else if (upper == "TESTSCRIPT") {
        testDemoScript();
    }
    else if (upper == "RUNDEMO") {
        script_executor::runDemo(false);
    }
    else if (upper == "RUNBAD") {
        script_executor::runDemo(true);
    }
    else if (upper == "RUNSD") {
        script_executor::runSdDemo();
    }
    else if (upper == "SDSTATUS") {
        sd_storage::printStatus();
    }
    else if (upper == "SDLS") {
        sd_storage::listScripts();
    }
    else if (upper == "SDREAD") {
        sd_storage::readExample();
    }
    else if (upper == "SCRIPTS") {
        script_manager::listScripts();
    }
    else if (upper == "SELECTED") {
        script_manager::printSelected();
    }
    else if (upper.startsWith("SELECT ")) {
        script_manager::selectScript(
            command.substring(7)
        );
    }
    else if (upper == "RUNSELECTED") {
        script_executor::runSelected();
    }
    else if (upper == "HELP") {
        Serial.println("Available commands:");
        Serial.println("  STATUS");
        Serial.println("  ARM");
        Serial.println("  STOP");
        Serial.println("  DISARM");
        Serial.println("  ERROR");
        Serial.println("  RESET");
        Serial.println("  PARSE <command>");
        Serial.println("  TESTSCRIPT");
        Serial.println("  RUNDEMO");
        Serial.println("  RUNBAD");
        Serial.println("  RUNSD");
        Serial.println("  SDSTATUS");
        Serial.println("  SDLS");
        Serial.println("  SDREAD");
        Serial.println("  RUNSELECTED");
    }
    else {
        Serial.println("[ERROR] UNKNOWN COMMAND: ");
        Serial.println(command);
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
            if (commandBuffer.length() < 180) {
                commandBuffer += c;
            }
            else {
                commandBuffer = "";

                Serial.println(
                    "[ERROR] COMMAND TOO LONG"
                );
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(1500);

    hid_mock::initialize();
    hid_usb::printStatus();
    safety::initialize();
    status_led::initialize();
    script_executor::initialize();

    Serial.println("[kUSB] BOOTING");

    printSystemInfo();

    sd_storage::begin();

    script_manager::initialize();

    oled_status::initialize();

    web_ui::begin();

    Serial.println("[kUSB] SYSTEM READY");
    Serial.println("[kUSB] Type HELP for commands");

    printStatus();
}

void loop() {
    updateSerialConsole();

    script_executor::update();

    status_led::update();

    oled_status::update();

    web_ui::update();

    uint32_t now = millis();

    if (now - lastHeartbeat >= HEARTBEAT_MS) {
        lastHeartbeat = now;

        Serial.print("[kUSB] HEARTBEAT: ");
        Serial.println(safety::getStateName());
    }

    delay(10);
}
