#pragma once
#include <Arduino.h>
#include <stdint.h>

namespace kusb {
namespace keymap {

// USB HID modifier bits for the standard eight-byte keyboard report.
constexpr uint8_t MOD_LCTRL  = 0x01;
constexpr uint8_t MOD_LSHIFT = 0x02;
constexpr uint8_t MOD_LALT   = 0x04;
constexpr uint8_t MOD_LGUI   = 0x08;
constexpr uint8_t MOD_RALT   = 0x40;  // AltGr on CH keyboards

enum class Layout : uint8_t { US, CH };

struct Stroke {
    uint8_t usage = 0;
    uint8_t modifiers = 0;
    bool deadKey = false;
};

bool parseLayout(const String& name, Layout& layout);
const char* layoutName(Layout layout);
bool asciiStroke(char ch, Layout layout, Stroke& out);
bool namedStroke(const String& name, Layout layout, Stroke& out);
bool modifierToken(const String& token, uint8_t& mask);

} // namespace keymap
} // namespace kusb
