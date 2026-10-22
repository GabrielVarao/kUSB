#pragma once

#include <Arduino.h>
#include <stdint.h>

namespace kusb {
namespace script_validator {

struct Result {
    bool valid = false;
    uint32_t lineCount = 0;
    uint32_t errorLine = 0;
    String error;
};

bool validate(
    const String& script,
    Result& result
);


}
}