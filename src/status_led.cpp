
#include <Arduino.h>

#include "status_led.h"
#include "safety_controller.h"

#ifdef KUSB_WOKWI

#include <Adafruit_NeoPixel.h>

namespace kusb {
namespace status_led {

namespace {

constexpr uint8_t LED_PIN = 1;
constexpr uint32_t BLINK_INTERVAL_MS = 400;

Adafruit_NeoPixel pixel(
    1,
    LED_PIN,
    NEO_GRB + NEO_KHZ800
);

bool initialized = false;
bool stateKnown = false;
bool blinkOn = true;

uint32_t lastBlinkAt = 0;
safety::State previousState = safety::State::DISARMED;

void setColor(uint8_t red, uint8_t green, uint8_t blue) {
    pixel.setPixelColor(0, pixel.Color(red, green, blue));
    pixel.show();
}

void render(safety::State state) {
    switch (state) {
        case safety::State::DISARMED:
            setColor(0, 0, 0);
            break;

        case safety::State::ARMED:
            setColor(255, 100, 0);
            break;

        case safety::State::RUNNING:
            if (blinkOn) {
                setColor(0, 255, 65);
            } else {
                setColor(0, 0, 0);
            }
            break;

        case safety::State::ERROR:
            setColor(255, 0, 0);
            break;
    }
}

} // namespace

void initialize() {
    pixel.begin();
    pixel.setBrightness(70);
    pixel.clear();
    pixel.show();

    initialized = true;
    stateKnown = false;

    Serial.println("[LED] INITIALIZED: GPIO1");
    update();
}

void update() {
    if (!initialized) {
        return;
    }

    const safety::State state = safety::getState();
    const uint32_t now = millis();

    // React immediately to any safety state transition.
    if (!stateKnown || state != previousState) {
        previousState = state;
        stateKnown = true;

        blinkOn = true;
        lastBlinkAt = now;

        render(state);

        Serial.print("[LED] STATE: ");
        Serial.println(safety::getStateName());

        return;
    }

    // Blink only when execution is running.
    // No delay() calls: STOP remains responsive.
    if (state == safety::State::RUNNING) {
        if (now - lastBlinkAt >= BLINK_INTERVAL_MS) {
            lastBlinkAt = now;
            blinkOn = !blinkOn;
            render(state);
        }
    }
}

}
}

#else

namespace kusb {
namespace status_led {

void initialize() {
    Serial.println("[LED] DISABLED: HARDWARE NOT VERIFIED");
}

void update() {}

}
}

#endif
