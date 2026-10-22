
#include <Arduino.h>

#include "oled_status.h"
#include "safety_controller.h"
#include "script_executor.h"
#include "script_manager.h"
#include "sd_storage.h"

namespace kusb {
namespace oled_status {

#ifdef KUSB_WOKWI

namespace {

String previousFrame;
bool initialized = false;

// At the default font size, a 128-pixel-wide
// SSD1306 can fit approximately 21 characters.
String fitLine(const String& value) {
    constexpr size_t MAX_CHARS = 21;

    if (value.length() <= MAX_CHARS) {
        return value;
    }

    return value.substring(0, MAX_CHARS);
}

String createFrame() {
    const String state = safety::getStateName();

    const String sdState =
        sd_storage::ready() ? "READY" : "ERROR";

    String selected =
        script_manager::getSelected();

    if (selected.isEmpty()) {
        selected = "NONE";
    }

    const String execution =
        script_executor::isActive()
            ? "RUNNING"
            : "IDLE";

    String frame;

    frame += fitLine("kUSB | " + state);
    frame += "\n";

    frame += fitLine("SD: " + sdState);
    frame += "\n";

    frame += fitLine("FILE: " + selected);
    frame += "\n";

    frame += fitLine("EXEC: " + execution);

    return frame;
}

} // namespace

void initialize() {
    previousFrame = "";
    initialized = true;

    Serial.println("[OLED MOCK] INITIALIZED");
    update();
}

void update() {
    if (!initialized) {
        return;
    }

    const String frame = createFrame();

    // Print only when displayed information changes.
    // No delays, polling timers or unnecessary redraws.
    if (frame == previousFrame) {
        return;
    }

    previousFrame = frame;

    Serial.println("[OLED MOCK] FRAME START");
    Serial.println(frame);
    Serial.println("[OLED MOCK] FRAME END");
}

#else

void initialize() {
    Serial.println(
        "[OLED] DISABLED: SPI HARDWARE PENDING"
    );
}

void update() {}

#endif

}
}
