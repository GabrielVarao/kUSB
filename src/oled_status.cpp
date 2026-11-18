#include <Arduino.h>

#include "oled_status.h"
#include "safety_controller.h"
#include "script_executor.h"
#include "script_manager.h"
#include "sd_storage.h"
#include "hid_transport.h"
#include "web_ui.h"

#if defined(KUSB_ENABLE_PHYSICAL_OLED) && !defined(KUSB_WOKWI)
#include "oled_spi_backend.h"
#endif

namespace kusb {
namespace oled_status {

namespace {
String previousFrame;
bool initialized = false;

String fitLine(const String& value) {
    constexpr size_t MAX_CHARS = 21;
    return value.length() <= MAX_CHARS
        ? value
        : value.substring(0, MAX_CHARS);
}

String createFrame() {
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    if (web_ui::credentialsVisible() &&
        safety::getState() == safety::State::DISARMED)
        return web_ui::credentialsFrame();
#endif
    String frame = fitLine("kUSB | " + String(safety::getStateName()));
    frame += "\n";

#ifdef KUSB_WOKWI
    // Preserve the familiar Wokwi four-line status display.
    frame += fitLine(String("SD: ") + (sd_storage::ready() ? "READY" : "ERROR"));
    frame += "\n";
    String selected = script_manager::getSelected();
    if (selected.isEmpty()) selected = "NONE";
    frame += fitLine("FILE: " + selected);
    frame += "\n";
    frame += fitLine(String("EXEC: ") + (script_executor::isActive() ? "RUNNING" : "IDLE"));
#else
    frame += fitLine(String("USB: ") +
        (hid_transport::ready() ? hid_transport::modeName() : "NOT READY"));
    frame += "\n";
    frame += fitLine(String("STORE: ") + (sd_storage::ready() ? sd_storage::mediumName() : "NONE"));
    frame += "\n";
    if (script_executor::isActive()) frame += "EXEC: RUNNING";
    else if (safety::getState() == safety::State::ERROR) frame += "HOLD BOOT TO RESET";
#if defined(KUSB_ENABLE_REAL_WEB)
    else if (!script_manager::getSelected().isEmpty()) {
        frame += fitLine("RUN: " + script_manager::getSelected());
    } else frame += "SELECT SCRIPT IN WEB";
#else
    else frame += "HOLD BOOT 1.2S";
#endif
#endif
    return frame;
}

} // namespace

void initialize() {
    previousFrame = "";
#ifdef KUSB_WOKWI
    initialized = true;
    Serial.println("[OLED MOCK] INITIALIZED");
#elif defined(KUSB_ENABLE_PHYSICAL_OLED)
    initialized = oled_spi_backend::initialize();
    Serial.println(initialized
        ? "[OLED] PHYSICAL STATUS ENABLED"
        : "[OLED] PHYSICAL STATUS INIT FAILED");
#else
    initialized = false;
    Serial.println("[OLED] DISABLED: SPI HARDWARE PENDING");
#endif
    update();
}

void update() {
    if (!initialized) return;
    const String frame = createFrame();
    if (frame == previousFrame) return;
#ifdef KUSB_WOKWI
    previousFrame = frame;
    Serial.println("[OLED MOCK] FRAME START");
    Serial.println(frame);
    Serial.println("[OLED MOCK] FRAME END");
#elif defined(KUSB_ENABLE_PHYSICAL_OLED)
    if (oled_spi_backend::renderFrame(frame)) previousFrame = frame;
#endif
}

}
}
