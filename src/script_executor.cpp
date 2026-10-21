
#include <Arduino.h>

#include "script_executor.h"
#include "duck_parser.h"
#include "safety_controller.h"
#include "hid_mock.h"

namespace kusb {
namespace script_executor {

namespace {

const char* const demoScript[] = {
    "REM kUSB safe demonstration",
    "DEFAULT_DELAY 100",
    "STRING Hello kUSB",
    "DELAY 3000",
    "STRINGLN Executor finished",
    "ENTER"
};

const char* const invalidScript[] = {
    "REM Error handling demonstration",
    "STRING Before error",
    "INVALID_COMMAND"
};

const char* const* activeScript = nullptr;

size_t totalLines = 0;
size_t currentLine = 0;

uint32_t nextStepAt = 0;
uint32_t defaultDelay = 0;

bool active = false;

// Validate every line before starting execution.
bool validateScript(
    const char* const* script,
    size_t count
) {
    Serial.println("[EXEC] PREFLIGHT START");

    for (size_t i = 0; i < count; ++i) {
        duck_parser::Command cmd;
        String error;

        uint32_t lineNumber =
            static_cast<uint32_t>(i + 1);

        if (!duck_parser::parseLine(
                String(script[i]),
                lineNumber,
                cmd,
                error
            )) {
            Serial.printf(
                "[EXEC] PREFLIGHT ERROR line %lu: %s\n",
                (unsigned long)lineNumber,
                error.c_str()
            );

            return false;
        }
    }

    Serial.println("[EXEC] PREFLIGHT PASSED");
    return true;
}

void fail(uint32_t line, const String& reason) {
    Serial.printf(
        "[EXEC] ERROR line %lu: %s\n",
        (unsigned long)line,
        reason.c_str()
    );

    active = false;
    safety::reportError();
}

}

void initialize() {
    active = false;
    activeScript = nullptr;
    totalLines = 0;
    currentLine = 0;
    defaultDelay = 0;
    nextStepAt = 0;
}

bool isActive() {
    return active;
}

bool runDemo(bool useInvalidScript) {
    if (
        active ||
        safety::getState() != safety::State::ARMED
    ) {
        Serial.println("[EXEC] DENIED: ARM REQUIRED");
        return false;
    }

    const char* const* candidateScript;
    size_t candidateLines;

    if (useInvalidScript) {
        candidateScript = invalidScript;
        candidateLines =
            sizeof(invalidScript) /
            sizeof(invalidScript[0]);
    }
    else {
        candidateScript = demoScript;
        candidateLines =
            sizeof(demoScript) /
            sizeof(demoScript[0]);
    }

    // The entire script must pass validation first.
    if (!validateScript(
            candidateScript,
            candidateLines
        )) {
        Serial.println("[EXEC] SCRIPT REJECTED");

        safety::reportError();
        return false;
    }

    if (!safety::startExecution()) {
        Serial.println("[EXEC] START DENIED");
        return false;
    }

    activeScript = candidateScript;
    totalLines = candidateLines;

    currentLine = 0;
    defaultDelay = 0;
    nextStepAt = millis();
    active = true;

    Serial.println("[EXEC] SCRIPT STARTED");
    return true;
}

void abort() {
    if (active) {
        Serial.printf(
            "[EXEC] ABORTED at line %lu\n",
            (unsigned long)(currentLine + 1)
        );
    }

    active = false;
}

void update() {
    if (!active) {
        return;
    }

    if (!safety::canSendHid()) {
        active = false;
        Serial.println("[EXEC] SAFETY ABORT");
        return;
    }

    uint32_t now = millis();

    if (static_cast<int32_t>(
            now - nextStepAt
        ) < 0) {
        return;
    }

    if (currentLine >= totalLines) {
        active = false;
        safety::finishExecution();

        Serial.println("[EXEC] FINISHED");
        return;
    }

    duck_parser::Command cmd;
    String error;

    uint32_t lineNumber =
        static_cast<uint32_t>(currentLine + 1);

    bool valid = duck_parser::parseLine(
        String(activeScript[currentLine]),
        lineNumber,
        cmd,
        error
    );

    if (!valid) {
        fail(lineNumber, error);
        return;
    }

    currentLine++;

    Serial.printf(
        "[EXEC] LINE %lu: %s\n",
        (unsigned long)lineNumber,
        duck_parser::typeName(cmd.type)
    );

    using Type = duck_parser::CommandType;

    switch (cmd.type) {

        case Type::EMPTY:
        case Type::COMMENT:
            return;

        case Type::DEFAULT_DELAY:
            defaultDelay = cmd.delayMs;
            return;

        case Type::DELAY:
            nextStepAt = millis() + cmd.delayMs;
            return;

        case Type::STRING:
            if (!hid_mock::sendText(cmd.text)) {
                fail(lineNumber, "HID operation denied");
                return;
            }
            break;

        case Type::STRINGLN:
            if (
                !hid_mock::sendText(cmd.text) ||
                !hid_mock::sendEnter()
            ) {
                fail(lineNumber, "HID operation denied");
                return;
            }
            break;

        case Type::ENTER:
            if (!hid_mock::sendEnter()) {
                fail(lineNumber, "HID operation denied");
                return;
            }
            break;

        default:
            fail(lineNumber, "Unsupported command");
            return;
    }

    nextStepAt = millis() + defaultDelay;
}

}
}
