#pragma once

#include <stdint.h>

namespace kusb {
namespace board {

// Firmware information
constexpr const char* FIRMWARE_VERSION = "0.1.0-dev";

// Native USB (ESP32-S3)
constexpr uint8_t USB_DM = 19;
constexpr uint8_t USB_DP = 20;

// SPI bus
constexpr uint8_t SPI_MOSI = 11;
constexpr uint8_t SPI_MISO = 13;
constexpr uint8_t SPI_SCK  = 12;

// microSD
constexpr uint8_t SD_CS = 10;

// OLED SSD1306 - provisional pins
constexpr uint8_t OLED_CS  = 9;
constexpr uint8_t OLED_DC  = 8;
constexpr uint8_t OLED_RST = 14;

// Other hardware
constexpr uint8_t RGB_LED = 1;
constexpr uint8_t BOOT_BUTTON = 0;

// Initial feature configuration
constexpr bool OLED_ENABLED = false;
constexpr bool SD_ENABLED = false;
constexpr bool HID_ENABLED = false;
constexpr bool WIFI_ENABLED = false;

// Security defaults
constexpr bool AUTORUN_ENABLED = false;

}
}