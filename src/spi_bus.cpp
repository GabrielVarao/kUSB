#include <Arduino.h>
#include <SPI.h>

#include "board_config.h"
#include "spi_bus.h"

namespace kusb {
namespace spi_bus {

namespace {

bool initialized = false;

// Provisional OLED CS assignment
// Do not enable physical OLED without PCB verification
constexpr uint8_t OLED_CS = 9;

}

void initialize() {
    if (initialized) {
        return;
    }

    // SD card must not be selected by default
    pinMode(board::SD_CS, OUTPUT);
    digitalWrite(board::SD_CS, HIGH);

    // When physical OLED support is explicitly enabled,
    // deselect it before SD card initialization
    // This flag must remain undefined for now
#if defined(KUSB_ENABLE_PHYSICAL_OLED) && !defined(KUSB_WOKWI)
    pinMode(OLED_CS, OUTPUT);
    digitalWrite(OLED_CS, HIGH);
#endif

    SPI.begin(
        board::SPI_SCK,
        board::SPI_MISO,
        board::SPI_MOSI,
        board::SD_CS
    );

    initialized = true;

    Serial.println("[SPI] BUS INITIALIZED");

    Serial.printf(
        "[SPI] SCK=%u MOSI=%u MISO=%u SD_CS=%u\n",
        (unsigned int)board::SPI_SCK,
        (unsigned int)board::SPI_MOSI,
        (unsigned int)board::SPI_MISO,
        (unsigned int)board::SD_CS
    );
}

bool isReady() {
    return initialized;
}

}
}