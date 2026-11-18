#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace kusb {
namespace duck_parser {


enum class CommandType : uint8_t {
    EMPTY,
    COMMENT,
    STRING,
    STRINGLN,
    DELAY,
    DEFAULT_DELAY,
    ENTER,
    KEY,
    LAYOUT
};

struct Command {
    CommandType type = CommandType::EMPTY;
    String text;
    uint32_t delayMs = 0;
    uint8_t modifiers = 0;
    uint32_t lineNumber = 0;
};

bool parseLine(
    const String& input,
    uint32_t lineNumber,
    Command& output,
    String& error
);

const char* typeName(CommandType type);

}
}