
#include <Arduino.h>

#include "script_executor.h"
#include "duck_parser.h"
#include "safety_controller.h"
#include "hid_transport.h"
#include "sd_storage.h"
#include "script_manager.h"
#include "script_validator.h"
#include "keymap.h"

namespace kusb {
namespace script_executor {

namespace {

constexpr size_t MAX_SCRIPT_BYTES = 4096;
constexpr uint32_t MAX_SCRIPT_LINES = 64;

#ifdef KUSB_HW05_DEMO
// Notepad-only macro demonstration. No system shortcuts or autorun.
const char* const DEMO_SCRIPT =
    "REM kUSB HW-05 named keys and keyboard layout demo\n"
    "LAYOUT CH\n"
    "DEFAULT_DELAY 120\n"
    "STRINGLN kUSB HW05 keyboard ready\n"
    "STRING BackspacX\n"
    "BACKSPACE\n"
    "STRING e\n"
    "ENTER\n"
    "STRING CH layout check\n"
    "ENTER\n"
    "STRING SHIFT 1 becomes plus:\n"
    "SPACE\n"
    "SHIFT 1\n"
    "ENTER\n";
#else
const char* const DEMO_SCRIPT =
    "REM kUSB safe demonstration\n"
    "DEFAULT_DELAY 100\n"
    "STRING Hello kUSB\n"
    "DELAY 3000\n"
    "STRINGLN Executor finished\n"
    "ENTER\n";
#endif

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

// Physical HID is transmitted one character per update. This keeps STOP
// responsive even when a STRING command is long.
String pendingText;
size_t pendingIndex = 0;
bool pendingEnter = false;
bool textPending = false;
bool pendingKeyRelease = false;
constexpr uint32_t HID_CHARACTER_INTERVAL_MS = 12;
constexpr uint32_t HID_KEY_HOLD_MS = 25;

void clearPending() {
    pendingText = "";
    pendingIndex = 0;
    pendingEnter = false;
    textPending = false;
    pendingKeyRelease = false;
}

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

    script_validator::Result result;

    if (!script_validator::validate(
        script,
        result
    )) {
        if (result.errorLine > 0) {
            Serial.printf(
                "[EXEC] PREFLIGHT ERROR line %lu: %s\n",
                (unsigned long)result.errorLine,
                result.error.c_str()
            );
        } else {
            Serial.printf(
                "[EXEC] PREFLIGHT ERROR: %s\n",
                result.error.c_str()
            );
        }

        return false;
    }

    Serial.printf(
        "[EXEC] PREFLIGHT PASSED: %lu lines\n",
        (unsigned long)result.lineCount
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
    clearPending();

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

    // A script must never start if the physical USB backend failed.
    if (!hid_transport::ready()) {
        activeScript = "";
        Serial.println("[EXEC] HID TRANSPORT NOT READY");
        safety::reportError();
        return false;
    }

    if (!safety::startExecution()) {
        activeScript = "";
        Serial.println("[EXEC] START DENIED");
        return false;
    }

    clearPending();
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
    clearPending();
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
    clearPending();
    hid_transport::releaseAll();

    cursor = 0;
}

void update() {
    if (!active) {
        return;
    }

    if (!safety::canSendHid()) {
        active = false;
        activeScript = "";
        clearPending();
        hid_transport::releaseAll();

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

    // A held named key is released on a separate loop tick. STOP always
    // runs first and releases any keys immediately.
    if (pendingKeyRelease) {
        hid_transport::releaseAll();
        pendingKeyRelease = false;
        nextStepAt = millis() + defaultDelay;
        return;
    }

    // Complete one USB key report per loop, rather than blocking STOP
    // for an entire STRING. Wokwi retains its original mock reporting.
    if (textPending) {
        if (pendingIndex < pendingText.length()) {
            if (!hid_transport::writeCharacter(
                    pendingText[pendingIndex]
                )) {
                fail(currentLine, "USB HID character failed");
                return;
            }
            ++pendingIndex;
            nextStepAt = millis() + HID_CHARACTER_INTERVAL_MS;
            return;
        }
        if (pendingEnter) {
            if (!hid_transport::sendEnter()) {
                fail(currentLine, "USB HID Enter failed");
                return;
            }
            pendingEnter = false;
            nextStepAt = millis() + HID_CHARACTER_INTERVAL_MS;
            return;
        }
        clearPending();
        nextStepAt = millis() + defaultDelay;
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
        case Type::STRINGLN:
            if (hid_transport::usesCharacterStream()) {
                pendingText = cmd.text;
                pendingIndex = 0;
                pendingEnter = cmd.type == Type::STRINGLN;
                textPending = true;
                nextStepAt = millis();
                return;
            }
            if (!hid_transport::sendText(cmd.text) ||
                (cmd.type == Type::STRINGLN &&
                 !hid_transport::sendEnter())) {
                fail(currentLine, "HID operation denied");
                return;
            }
            break;

        case Type::ENTER:
            if (!hid_transport::sendEnter()) {
                fail(currentLine, "HID operation denied");
                return;
            }
            break;

        case Type::LAYOUT: {
            keymap::Layout selected;
            if (!keymap::parseLayout(cmd.text, selected) ||
                !hid_transport::setLayout(selected)) {
                fail(currentLine, "Invalid or denied layout");
                return;
            }
            break;
        }

        case Type::KEY:
            if (!hid_transport::pressNamedKey(cmd.text, cmd.modifiers)) {
                fail(currentLine, "Keypress failed");
                return;
            }
            pendingKeyRelease = true;
            nextStepAt = millis() + HID_KEY_HOLD_MS;
            return;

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
