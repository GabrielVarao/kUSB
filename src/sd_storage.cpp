
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>

#include "board_config.h"
#include "sd_storage.h"

namespace kusb {
namespace sd_storage {

namespace {

bool mounted = false;

constexpr uint32_t SD_SPI_FREQUENCY = 4000000;
constexpr size_t MAX_PREVIEW_BYTES = 4096;

}

bool begin() {
    mounted = false;

    if (!board::SD_ENABLED) {
        Serial.println("[SD] DISABLED");
        return false;
    }

    Serial.println("[SD] INITIALIZING");

    pinMode(board::SD_CS, OUTPUT);
    digitalWrite(board::SD_CS, HIGH);

    SPI.begin(
        board::SPI_SCK,
        board::SPI_MISO,
        board::SPI_MOSI,
        board::SD_CS
    );

    if (!SD.begin(
        board::SD_CS,
        SPI,
        SD_SPI_FREQUENCY
    )) {
        Serial.println("[SD] MOUNT FAILED");
        return false;
    }

    mounted = true;

    Serial.println("[SD] MOUNT SUCCESS");

    Serial.printf(
        "[SD] CAPACITY: %llu bytes\n",
        (unsigned long long)SD.totalBytes()
    );

    return true;
}

bool ready() {
    return mounted;
}

void printStatus() {
    Serial.print("[SD] STATUS: ");
    Serial.println(mounted ? "READY" : "NOT READY");
}

void listScripts() {
    if (!mounted) {
        Serial.println("[SD] ERROR: NOT READY");
        return;
    }

    File directory = SD.open("/scripts");

    if (!directory || !directory.isDirectory()) {
        Serial.println(
            "[SD] ERROR: /scripts directory missing"
        );

        if (directory) {
            directory.close();
        }

        return;
    }

    Serial.println("[SD] SCRIPT LIST:");

    File entry = directory.openNextFile();

    while (entry) {
        if (!entry.isDirectory()) {
            Serial.printf(
                "[SD] %s (%lu bytes)\n",
                entry.name(),
                (unsigned long)entry.size()
            );
        }

        entry.close();
        entry = directory.openNextFile();
    }

    directory.close();
    Serial.println("[SD] LIST END");
}

void readExample() {
    if (!mounted) {
        Serial.println("[SD] ERROR: NOT READY");
        return;
    }

    const char* path = "/scripts/hello.duck";

    File file = SD.open(path, FILE_READ);

    if (!file || file.isDirectory()) {
        Serial.println("[SD] ERROR: FILE NOT FOUND");

        if (file) {
            file.close();
        }

        return;
    }

    if (file.size() > MAX_PREVIEW_BYTES) {
        Serial.println("[SD] ERROR: FILE TOO LARGE");
        file.close();
        return;
    }

    Serial.println("[SD] FILE CONTENT START");

    while (file.available()) {
        Serial.write(file.read());
    }

    Serial.println();
    Serial.println("[SD] FILE CONTENT END");

    file.close();
}

}
}
