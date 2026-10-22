
#include <Arduino.h>

#include "script_validator.h"
#include "duck_parser.h"

namespace kusb {
namespace script_validator {

namespace {

constexpr size_t MAX_SCRIPT_BYTES = 4096;
constexpr uint32_t MAX_SCRIPT_LINES = 64;

}

bool validate(
    const String& script,
    Result& result
) {
    result = Result{};

    if (
        script.isEmpty() ||
        script.length() > MAX_SCRIPT_BYTES
    ) {
        result.error = "Invalid script size";
        return false;
    }

    size_t position = 0;

    while (position < script.length()) {
        if (result.lineCount >= MAX_SCRIPT_LINES) {
            result.errorLine = result.lineCount + 1;
            result.error = "Too many lines";
            return false;
        }

        int newline = script.indexOf(
            '\n',
            static_cast<unsigned int>(position)
        );

        String line;

        if (newline < 0) {
            line = script.substring(position);
            position = script.length();
        } else {
            line = script.substring(
                position,
                static_cast<size_t>(newline)
            );

            position =
                static_cast<size_t>(newline) + 1;
        }

        ++result.lineCount;

        duck_parser::Command command;
        String error;

        if (!duck_parser::parseLine(
            line,
            result.lineCount,
            command,
            error
        )) {
            result.errorLine = result.lineCount;
            result.error = error;
            return false;
        }
    }

    result.valid = true;
    return true;
}

}
}
