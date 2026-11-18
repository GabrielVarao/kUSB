
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ========================================
// kUSB - HW-02 OLED Hardware Smoke Test
// ========================================

constexpr int PIN_SPI_SCK  = 12;
constexpr int PIN_SPI_MISO = 13;
constexpr int PIN_SPI_MOSI = 11;

constexpr int PIN_SD_CS    = 10;

// Verify these against Raphael's final PCB.
constexpr int PIN_OLED_CS  = 39;
constexpr int PIN_OLED_DC  = 8;
constexpr int PIN_OLED_RST = 14;

Adafruit_SSD1306 display(
    128,
    32,
    &SPI,
    PIN_OLED_DC,
    PIN_OLED_RST,
    PIN_OLED_CS,
    1000000UL
);

void setup() {
    Serial.begin(115200);
    delay(1500);

    Serial.println();
    Serial.println("==========================");
    Serial.println("kUSB - OLED HARDWARE TEST");
    Serial.println("==========================");

    // Ensure neither SPI device is selected.
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_SD_CS, HIGH);

    pinMode(PIN_OLED_CS, OUTPUT);
    digitalWrite(PIN_OLED_CS, HIGH);

    // Initialize the shared SPI bus.
    SPI.begin(
        PIN_SPI_SCK,
        PIN_SPI_MISO,
        PIN_SPI_MOSI,
        PIN_SD_CS
    );

    Serial.println("[SPI] Initialized");
    Serial.println("[OLED] Initializing...");

    // false: preserve our custom SPI pin mapping.
    if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        0,
        true,
        false
    )) {
        Serial.println("[OLED] Initialization failed");
        return;
    }

    Serial.println("[OLED] Drawing test screen");

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println("kUSB - HARDWARE TEST");

    display.setCursor(0, 12);
    display.println("ESP32-S3  OLED SPI");

    display.setCursor(0, 24);
    display.println("FIRST BOOT!");

    display.display();

    Serial.println("[OLED] Display commands sent");
}

void loop() {
    delay(1000);
}
