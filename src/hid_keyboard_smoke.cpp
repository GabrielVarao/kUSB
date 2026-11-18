
#include <Arduino.h>
#include <USB.h>
#include <USBHIDKeyboard.h>

// ==========================================
// kUSB - HW-03
// USB HID Keyboard Hardware Test
//
// Only sends text after physical BOOT press.
// No autorun. No script execution.
// ==========================================

#if ARDUINO_USB_MODE != 0
#error "USB OTG mode is required for HID"
#endif

#if ARDUINO_USB_CDC_ON_BOOT != 0
#error "Disable USB CDC on boot for this isolated test"
#endif

namespace {

USBHIDKeyboard keyboard;

constexpr uint8_t BOOT_PIN = 0;
constexpr uint32_t DEBOUNCE_MS = 250;

bool previousPressed = false;
uint32_t lastPressMs = 0;

} // namespace

void setup() {
    pinMode(BOOT_PIN, INPUT_PULLUP);

    // Register the keyboard before starting USB.
    keyboard.begin();

    // Start the native USB device stack.
    USB.begin();
}

void loop() {
    const bool pressed =
        digitalRead(BOOT_PIN) == LOW;

    const uint32_t now = millis();

    // Only trigger on a new physical button press.
    if (
        pressed &&
        !previousPressed &&
        now - lastPressMs >= DEBOUNCE_MS
    ) {
        lastPressMs = now;

        keyboard.print("kUSB HID OK");
        keyboard.write(KEY_RETURN);

        // Ensure no key remains held.
        keyboard.releaseAll();
    }

    previousPressed = pressed;
    delay(5);
}
