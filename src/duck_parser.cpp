
#include "duck_parser.h"
#include "keymap.h"

namespace kusb {
namespace duck_parser {

namespace {

constexpr uint32_t MAX_DELAY_MS = 60000;
constexpr size_t MAX_LINE_LENGTH = 160;

bool parseDelay(
    const String& value,
    uint32_t& result
) {
    if (value.isEmpty()) {
        return false;
    }

    uint32_t number = 0;

    for (size_t i = 0; i < value.length(); i++) {
        char c = value[i];

        if (c < '0' || c > '9') {
            return false;
        }

        uint32_t digit =
            static_cast<uint32_t>(c - '0');

        // Check BEFORE multiplication to prevent overflow.
        if (number > (MAX_DELAY_MS - digit) / 10u) {
            return false;
        }

        number = number * 10u + digit;
    }

    result = number;
    return true;
}

}

bool parseLine(
    const String& input,
    uint32_t lineNumber,
    Command& output,
    String& error
) {
    output = Command{};
    output.lineNumber = lineNumber;
    error = "";

    if (input.length() > MAX_LINE_LENGTH) {
        error = "Line too long";
        return false;
    }

    String line = input;
    line.trim();

    if (line.isEmpty()) {
        output.type = CommandType::EMPTY;
        return true;
    }

    if (line.startsWith("//")) {
        output.type = CommandType::COMMENT;
        return true;
    }

    int separator = line.indexOf(' ');

    String keyword = separator < 0
        ? line
        : line.substring(0, separator);

    String argument = separator < 0
        ? ""
        : line.substring(separator + 1);

    keyword.toUpperCase();
    argument.trim();

    if (keyword == "REM") {
        output.type = CommandType::COMMENT;
        return true;
    }

    if (keyword == "STRING" || keyword == "STRINGLN") {
        if (argument.isEmpty()) {
            error = "Missing text";
            return false;
        }

        output.type = keyword == "STRING"
            ? CommandType::STRING
            : CommandType::STRINGLN;

        output.text = argument;
        return true;
    }

    if (keyword == "ENTER") {
        if (!argument.isEmpty()) {
            error = "ENTER takes no arguments";
            return false;
        }

        output.type = CommandType::ENTER;
        return true;
    }

    if (
        keyword == "DELAY" ||
        keyword == "WAIT" ||
        keyword == "DEFAULT_DELAY" ||
        keyword == "DEFAULTDELAY"
    ) {
        uint32_t delayMs = 0;

        if (!parseDelay(argument, delayMs)) {
            error = "Invalid delay (0-60000 ms)";
            return false;
        }

        const bool isNormalDelay = 
            keyword == "DELAY" ||
            keyword == "WAIT"; 
        
        output.type = isNormalDelay
            ? CommandType::DELAY
            : CommandType::DEFAULT_DELAY;

        output.delayMs = delayMs;
        return true;
    }

    if (keyword == "LAYOUT" || keyword == "KEYBOARD_LAYOUT") {
        keymap::Layout selected;
        if (!keymap::parseLayout(argument, selected)) {
            error = "Layout must be US or CH";
            return false;
        }
        output.type = CommandType::LAYOUT;
        output.text = keymap::layoutName(selected);
        return true;
    }

    // DuckScript-style one-line named keys and modifier combinations.
    // Supports: TAB, BACKSPACE, LEFT, CTRL A, SHIFT TAB, CTRL+SHIFT+S,
    // KEY F5, etc. Modifiers alone never form an executable command.
    String shortcut = keyword == "KEY" ? argument : line;
    shortcut.replace('+', ' ');
    shortcut.trim();
    uint8_t modifiers = 0;
    String keyName;
    bool invalid = shortcut.isEmpty();
    unsigned tokens = 0;
    size_t position = 0;
    while (!invalid && position < shortcut.length()) {
        while (position < shortcut.length() && shortcut[position] == ' ') ++position;
        if (position >= shortcut.length()) break;
        size_t end = position;
        while (end < shortcut.length() && shortcut[end] != ' ') ++end;
        String token = shortcut.substring(position, end);
        token.toUpperCase();
        position = end;
        ++tokens;
        if (tokens > 5 || !keyName.isEmpty()) { invalid = true; break; }
        uint8_t mask = 0;
        if (keymap::modifierToken(token, mask)) {
            if (modifiers & mask) { invalid = true; break; }
            modifiers |= mask;
        } else {
            keyName = token;
        }
    }
    keymap::Stroke stroke;
    if (!invalid && !keyName.isEmpty() &&
        keymap::namedStroke(keyName, keymap::Layout::US, stroke)) {
        output.type = CommandType::KEY;
        output.text = keyName;
        output.modifiers = modifiers;
        return true;
    }

    error = "Unknown or invalid command: " + keyword;
    return false;
}

const char* typeName(CommandType type) {
    switch (type) {
        case CommandType::EMPTY:
            return "EMPTY";

        case CommandType::COMMENT:
            return "COMMENT";

        case CommandType::STRING:
            return "STRING";

        case CommandType::STRINGLN:
            return "STRINGLN";

        case CommandType::DELAY:
            return "DELAY";

        case CommandType::DEFAULT_DELAY:
            return "DEFAULT_DELAY";

        case CommandType::ENTER:
            return "ENTER";

        case CommandType::KEY:
            return "KEY";

        case CommandType::LAYOUT:
            return "LAYOUT";
    }

    return "UNKNOWN";
}

}
}
