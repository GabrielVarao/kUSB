#include "keymap.h"

namespace kusb {
namespace keymap {
namespace {

constexpr uint8_t HID_A = 0x04;
constexpr uint8_t HID_1 = 0x1E;
constexpr uint8_t HID_0 = 0x27;
constexpr uint8_t HID_ENTER = 0x28;
constexpr uint8_t HID_SPACE = 0x2C;

void make(Stroke& out, uint8_t usage, uint8_t mods = 0,
          bool dead = false) {
    out.usage = usage;
    out.modifiers = mods;
    out.deadKey = dead;
}

bool alphabet(char ch, Layout layout, Stroke& out) {
    if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))) {
        return false;
    }
    const bool uppercase = ch >= 'A' && ch <= 'Z';
    char lower = uppercase ? char(ch - 'A' + 'a') : ch;
    // The Swiss physical keyboard swaps the Y and Z positions.
    if (layout == Layout::CH) {
        if (lower == 'y') lower = 'z';
        else if (lower == 'z') lower = 'y';
    }
    make(out, uint8_t(HID_A + (lower - 'a')),
         uppercase ? MOD_LSHIFT : 0);
    return true;
}

bool digit(char ch, Stroke& out) {
    if (ch >= '1' && ch <= '9') {
        make(out, uint8_t(HID_1 + (ch - '1')));
        return true;
    }
    if (ch == '0') {
        make(out, HID_0);
        return true;
    }
    return false;
}

// Swiss-German keyboard: ISO PC physical positions, as described by
// XKB ch(basic). This mapping covers printable 7-bit ASCII only.
// For dead accents, a following space commits the literal character.
bool swissPunctuation(char ch, Stroke& out) {
    const uint8_t S = MOD_LSHIFT;
    const uint8_t G = MOD_RALT;
    switch (ch) {
        case ' ': make(out, 0x2C); break;
        case '!': make(out, 0x30, S); break;   // shift + AD12
        case '"': make(out, 0x1F, S); break;
        case '#': make(out, 0x20, G); break;
        case '$': make(out, 0x31); break;
        case '%': make(out, 0x22, S); break;
        case '&': make(out, 0x23, S); break;
        case '\'': make(out, 0x2D); break;
        case '(': make(out, 0x25, S); break;
        case ')': make(out, 0x26, S); break;
        case '*': make(out, 0x20, S); break;
        case '+': make(out, 0x1E, S); break;
        case ',': make(out, 0x36); break;
        case '-': make(out, 0x38); break;
        case '.': make(out, 0x37); break;
        case '/': make(out, 0x24, S); break;
        case ':': make(out, 0x37, S); break;
        case ';': make(out, 0x36, S); break;
        case '<': make(out, 0x64); break;      // ISO non-US key
        case '=': make(out, 0x27, S); break;
        case '>': make(out, 0x64, S); break;
        case '?': make(out, 0x2D, S); break;
        case '@': make(out, 0x1F, G); break;
        case '[': make(out, 0x2F, G); break;
        case '\\':make(out, 0x64, G); break;
        case ']': make(out, 0x30, G); break;
        case '^': make(out, 0x2E, 0, true); break;
        case '_': make(out, 0x38, S); break;
        case '`': make(out, 0x2E, S, true); break;
        case '{': make(out, 0x34, G); break;
        case '|': make(out, 0x24, G); break;
        case '}': make(out, 0x31, G); break;
        case '~': make(out, 0x2E, G, true); break;
        default: return false;
    }
    return true;
}

bool usPunctuation(char ch, Stroke& out) {
    const uint8_t S = MOD_LSHIFT;
    switch (ch) {
        case ' ': make(out, 0x2C); break;
        case '!': make(out, 0x1E, S); break;
        case '"': make(out, 0x34, S); break;
        case '#': make(out, 0x20, S); break;
        case '$': make(out, 0x21, S); break;
        case '%': make(out, 0x22, S); break;
        case '&': make(out, 0x24, S); break;
        case '\'': make(out, 0x34); break;
        case '(': make(out, 0x26, S); break;
        case ')': make(out, 0x27, S); break;
        case '*': make(out, 0x25, S); break;
        case '+': make(out, 0x2E, S); break;
        case ',': make(out, 0x36); break;
        case '-': make(out, 0x2D); break;
        case '.': make(out, 0x37); break;
        case '/': make(out, 0x38); break;
        case ':': make(out, 0x33, S); break;
        case ';': make(out, 0x33); break;
        case '<': make(out, 0x36, S); break;
        case '=': make(out, 0x2E); break;
        case '>': make(out, 0x37, S); break;
        case '?': make(out, 0x38, S); break;
        case '@': make(out, 0x1F, S); break;
        case '[': make(out, 0x2F); break;
        case '\\':make(out, 0x31); break;
        case ']': make(out, 0x30); break;
        case '^': make(out, 0x23, S); break;
        case '_': make(out, 0x2D, S); break;
        case '`': make(out, 0x35); break;
        case '{': make(out, 0x2F, S); break;
        case '|': make(out, 0x31, S); break;
        case '}': make(out, 0x30, S); break;
        case '~': make(out, 0x35, S); break;
        default: return false;
    }
    return true;
}

} // namespace

bool parseLayout(const String& input, Layout& result) {
    String name = input;
    name.trim();
    name.toUpperCase();
    if (name == "US" || name == "EN_US") { result = Layout::US; return true; }
    if (name == "CH" || name == "DE_CH" || name == "SWISS") {
        result = Layout::CH; return true;
    }
    return false;
}

const char* layoutName(Layout layout) {
    return layout == Layout::CH ? "CH" : "US";
}

bool asciiStroke(char ch, Layout layout, Stroke& out) {
    out = Stroke{};
    if (alphabet(ch, layout, out) || digit(ch, out)) return true;
    return layout == Layout::CH
        ? swissPunctuation(ch, out)
        : usPunctuation(ch, out);
}

bool namedStroke(const String& input, Layout layout, Stroke& out) {
    String name = input;
    name.trim();
    name.toUpperCase();
    out = Stroke{};
    if (name.length() == 1) {
        char c = name[0];
        if (alphabet(c, layout, out) || digit(c, out)) {
            // Named keys refer to their physical base position;
            // SHIFT must be an explicit modifier in DuckScript.
            out.modifiers = 0;
            return true;
        }
    }
    if (name == "ENTER" || name == "RETURN") make(out, HID_ENTER);
    else if (name == "ESC" || name == "ESCAPE") make(out, 0x29);
    else if (name == "BACKSPACE" || name == "BKSP") make(out, 0x2A);
    else if (name == "TAB") make(out, 0x2B);
    else if (name == "SPACE") make(out, HID_SPACE);
    else if (name == "CAPSLOCK") make(out, 0x39);
    else if (name == "PRINTSCREEN") make(out, 0x46);
    else if (name == "SCROLLLOCK") make(out, 0x47);
    else if (name == "PAUSE") make(out, 0x48);
    else if (name == "INSERT") make(out, 0x49);
    else if (name == "HOME") make(out, 0x4A);
    else if (name == "PAGEUP") make(out, 0x4B);
    else if (name == "DELETE" || name == "DEL") make(out, 0x4C);
    else if (name == "END") make(out, 0x4D);
    else if (name == "PAGEDOWN") make(out, 0x4E);
    else if (name == "RIGHT" || name == "RIGHTARROW") make(out, 0x4F);
    else if (name == "LEFT" || name == "LEFTARROW") make(out, 0x50);
    else if (name == "DOWN" || name == "DOWNARROW") make(out, 0x51);
    else if (name == "UP" || name == "UPARROW") make(out, 0x52);
    else if (name == "NUMLOCK") make(out, 0x53);
    else if (name.length() >= 2 && name[0] == 'F') {
        String number = name.substring(1);
        uint8_t n = 0;
        for (size_t i = 0; i < number.length(); ++i) {
            if (number[i] < '0' || number[i] > '9') return false;
            if (n > 24) return false;
            n = uint8_t(n * 10 + (number[i] - '0'));
        }
        if (n < 1 || n > 12) return false;
        make(out, uint8_t(0x3A + n - 1));
    } else return false;
    return true;
}

bool modifierToken(const String& input, uint8_t& mask) {
    String mod = input;
    mod.toUpperCase();
    if (mod == "CTRL" || mod == "CONTROL") mask = MOD_LCTRL;
    else if (mod == "SHIFT") mask = MOD_LSHIFT;
    else if (mod == "ALT") mask = MOD_LALT;
    else if (mod == "GUI" || mod == "WIN" || mod == "WINDOWS") mask = MOD_LGUI;
    else if (mod == "ALTGR" || mod == "RALT") mask = MOD_RALT;
    else return false;
    return true;
}

} // namespace keymap
} // namespace kusb
