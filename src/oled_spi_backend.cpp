#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "oled_spi_backend.h"

#include "spi_bus.h"
#include "board_config.h"

namespace kusb {
namespace oled_spi_backend {

namespace {

// Display properties

constexpr uint8_t OLED_WIDTH = 128;
constexpr uint8_t OLED_HEIGHT = 32;

// Use the final board mapping shared with SD/SPI and the OLED test.
constexpr uint8_t OLED_CS = board::OLED_CS;
constexpr uint8_t OLED_DC = board::OLED_DC;
constexpr uint8_t OLED_RESET = board::OLED_RST;

// Shared SPI bus:
// SCK  = GPIO12
// MOSI = GPIO11
// MISO = GPIO13 (used by microSD)
//
// GPIO10 is reserved for microSD CS

constexpr uint32_t OLED_SPI_SPEED = 1000000; // HW-02 tested value

// Hardware SPI rather than software bit-banging
Adafruit_SSD1306 display(
    OLED_WIDTH,
    OLED_HEIGHT,
    &SPI,
    OLED_DC,
    OLED_RESET,
    OLED_CS,
    OLED_SPI_SPEED
);

bool initialized = false;

}

void prepareChipSelect() {
    pinMode(OLED_CS, OUTPUT);
    digitalWrite(OLED_CS, HIGH);
}

bool initialize() {
    if (initialized) {
        return true;
    }

    if (!spi_bus::isReady()) {
        Serial.println("[OLED SPI] ERROR: SPI BUS NOT READY");
        return false;
    }

    // The shared SPI bus must already have been
    // initialized with the correct board pins.
    //
    // In kUSB this will occur through sd_storage.
    // Do not reinitialize SPI here

    prepareChipSelect();

    // periphBegin=false;
    // do not call SPI.begin() agian.
    // 
    // reset=true
    // use the dedicated OLED reset pin.
    if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        0,
        true,
        false
    )) {
        Serial.println("[OLED SPI] INIT FAILED");
        return false;
    }

    display.clearDisplay();

    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);

    display.display();

    initialized = true;

    Serial.println("[OLED SPI] INITIALIZED");
    Serial.println("[OLED SPI] MODE: HARDWARE SPI");
    Serial.println("[OLED SPI] RESOLUTION: 128x32");

    return true;
}

bool renderFrame(const String& frame) {
    if (!initialized) {
        return false;
    }

    display.clearDisplay();
    display.setCursor(0, 0);

    // The status module already prepares
    // four lines of up to 21 characters
    display.print(frame);

    display.display();

    return true;

}

bool isReady() {
    return initialized;
}

}
}