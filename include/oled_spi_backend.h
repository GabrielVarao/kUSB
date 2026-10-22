#pragma once

#include <Arduino.h>

namespace kusb {
namespace oled_spi_backend {

// Prepare the OLED chip-select pin before SPI startup
void prepareChipSelect();

// Initialize the physical SSD1306 after SPI is ready
bool initialize();

// Render a four-line status frame.
bool renderFrame(const String& frame);

bool isReady();


}
}