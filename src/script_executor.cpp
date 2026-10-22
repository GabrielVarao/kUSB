
#include <Arduino.h>

#include "script_executor.h"
#include "duck_parser.h"
#include "safety_controller.h"
#include "hid_mock.h"
#include "sd_storage.h"
#include "script_manager.h"

namespace kusb {
namespace script_executor {

namespace {

constexpr size_t MAX_SCRIPT_BYTES = 4096;
constexpr uint32_t MAX_SCRIPT_LINES = 64;

const char* const DEMO_SCRIPT =
    "REM kUSB safe demonstration\n"
    "DEFAULT_DELAY 100\n"
    "STRING Hello kUSB\n"
    "DELAY 3000\n"
    "STRINGLN Executor finished\n"
    "ENTER\n";

const char* const INVALID_SCRIPT =
    "REM Error handling demonstration\n"
    "STRING Before error\n"
    "INVALID_COMMAND\n";

String activeScript;

size_t cursor = 0;

uint32_t currentLine = 0;
uint32_t nextStepAt = 0;
uint32_t defaultDelay = 0;

bool active = false;

// Read one line from a script stored in RAM.
bool nextLine(
    const String& text,
    size_t& position,
    String& line
) {
    if (position >= text.length()) {
        return false;
    }

    int newline = text.indexOf(
        '\n',
        static_cast<unsigned int>(position)
    );

    if (newline < 0) {
        line = text.substring(position);
        position = text.length();
    } else {
        line = text.substring(
            position,
            static_cast<size_t>(newline)
        );

        position = static_cast<size_t>(newline) + 1;
    }

    return true;
}

// Validate all lines BEFORE executing any command.
bool validateScript(const String& script) {
    Serial.println("[EXEC] PREFLIGHT START");

    if (
        script.isEmpty() ||
        script.length() > MAX_SCRIPT_BYTES
    ) {
        Serial.println(
            "[EXEC] PREFLIGHT ERROR: INVALID SIZE"
        );
        return false;
    }

    size_t position = 0;
    uint32_t lineNumber = 0;

    String line;

    while (nextLine(script, position, line)) {
        ++lineNumber;

        if (lineNumber > MAX_SCRIPT_LINES) {
            Serial.println(
                "[EXEC] PREFLIGHT ERROR: TOO MANY LINES"
            );
            return false;
        }

        duck_parser::Command command;
        String error;

        if (!duck_parser::parseLine(
                line,
                lineNumber,
                command,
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

    Serial.printf(
        "[EXEC] PREFLIGHT PASSED: %lu lines\n",
        (unsigned long)lineNumber
    );

    return true;
}

// Enter ERROR and trigger the HID release callback.
void fail(
    uint32_t line,
    const String& reason
) {
    Serial.printf(
        "[EXEC] ERROR line %lu: %s\n",
        (unsigned long)line,
        reason.c_str()
    );

    active = false;
    activeScript = "";

    safety::reportError();
}

// Shared start procedure for all script sources.
bool startText(
    const String& script,
    const char* source
) {
    if (
        active ||
        safety::getState() != safety::State::ARMED
    ) {
        Serial.println(
            "[EXEC] DENIED: ARM REQUIRED"
        );
        return false;
    }

    if (
        script.isEmpty() ||
        script.length() > MAX_SCRIPT_BYTES
    ) {
        Serial.println("[EXEC] INVALID SCRIPT SIZE");
        safety::reportError();
        return false;
    }

    // Independent copy protects the execution data.
    activeScript = script;

    if (activeScript.length() != script.length()) {
        Serial.println("[EXEC] MEMORY ERROR");
        activeScript = "";
        safety::reportError();
        return false;
    }

    // Nothing executes if validation fails.
    if (!validateScript(activeScript)) {
        Serial.println("[EXEC] SCRIPT REJECTED");

        activeScript = "";
        safety::reportError();
        return false;
    }

    if (!safety::startExecution()) {
        activeScript = "";
        Serial.println("[EXEC] START DENIED");
        return false;
    }

    cursor = 0;
    currentLine = 0;
    defaultDelay = 0;
    nextStepAt = millis();

    active = true;

    Serial.print("[EXEC] SOURCE: ");
    Serial.println(source);

    Serial.println("[EXEC] SCRIPT STARTED");

    return true;
}

} // namespace

void initialize() {
    active = false;
    activeScript = "";

    cursor = 0;
    currentLine = 0;
    defaultDelay = 0;
    nextStepAt = 0;
}

bool isActive() {
    return active;
}

bool runDemo(bool invalidScript) {
    return startText(
        String(
            invalidScript
                ? INVALID_SCRIPT
                : DEMO_SCRIPT
        ),
        "internal:demo"
    );
}

// New: execute a script loaded from microSD.
bool runSdDemo() {
    if (
        active ||
        safety::getState() != safety::State::ARMED
    ) {
        Serial.println(
            "[EXEC] DENIED: ARM REQUIRED"
        );
        return false;
    }

    String content;
    String error;

    if (!sd_storage::loadExample(content, error)) {
        Serial.print("[EXEC] SD LOAD ERROR: ");
        Serial.println(error);

        safety::reportError();
        return false;
    }

    return startText(
        content,
        "sd:/scripts/hello.duck"
    );
}

bool runSelected() {
    if (
        active ||
        safety::getState() != safety::State::ARMED
    ) {
        Serial.println(
            "[EXEC] DENIED: ARM REQUIRED"
        );
        return false;
    }

    const String filename =
        script_manager::getSelected();

    if(filename.isEmpty()) {
        Serial.println(
            "[EXEC] DENIED: NO SCRIPT SELECTED"
        );
        return false;
    }

    String content;
    String error;

    if (!sd_storage::loadScript(
        filename,
        content,
        error
    )) {
        Serial.print("[EXEC] SD LOAD ERROR: ");
        Serial.println(error);

        safety::reportError();
        return false;
    }

    const String source =
        "sd:/scripts/" + filename;

    // Reuse the existing safety gate and full preflight.

    return startText(
        content,
        source.c_str()
    );
}

void abort() {
    if (active) {
        Serial.printf(
            "[EXEC] ABORTED before line %lu\n",
            (unsigned long)(currentLine + 1)
        );
    }

    active = false;
    activeScript = "";

    cursor = 0;
}

void update() {
    if (!active) {
        return;
    }

    if (!safety::canSendHid()) {
        active = false;
        activeScript = "";

        Serial.println("[EXEC] SAFETY ABORT");
        return;
    }

    uint32_t now = millis();

    // Non-blocking wait, safe across millis() wraparound.
    if (
        static_cast<int32_t>(now - nextStepAt) < 0
    ) {
        return;
    }

    String line;

    // End of script.
    if (!nextLine(activeScript, cursor, line)) {
        active = false;
        activeScript = "";

        safety::finishExecution();

        Serial.println("[EXEC] FINISHED");
        return;
    }

    ++currentLine;

    duck_parser::Command cmd;
    String error;

    if (!duck_parser::parseLine(
            line,
            currentLine,
            cmd,
            error
        )) {
        fail(currentLine, error);
        return;
    }

    Serial.printf(
        "[EXEC] LINE %lu: %s\n",
        (unsigned long)currentLine,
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
                fail(
                    currentLine,
                    "HID operation denied"
                );
                return;
            }
            break;

        case Type::STRINGLN:
            if (
                !hid_mock::sendText(cmd.text) ||
                !hid_mock::sendEnter()
            ) {
                fail(
                    currentLine,
                    "HID operation denied"
                );
                return;
            }
            break;

        case Type::ENTER:
            if (!hid_mock::sendEnter()) {
                fail(
                    currentLine,
                    "HID operation denied"
                );
                return;
            }
            break;

        default:
            fail(
                currentLine,
                "Unsupported command"
            );
            return;
    }

    nextStepAt = millis() + defaultDelay;
}

} // namespace script_executor
} // namespace kusb
