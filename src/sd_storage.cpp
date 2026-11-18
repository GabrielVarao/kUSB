
#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#if defined(KUSB_ENABLE_FLASH_STORAGE) && !defined(KUSB_WOKWI)
#include <LittleFS.h>
#endif

#include "board_config.h"
#include "sd_storage.h"
#include "spi_bus.h"

namespace kusb {


namespace sd_storage {

namespace {

bool mounted = false;
bool usingSd = false;

constexpr uint32_t SD_SPI_FREQUENCY = 4000000;
constexpr size_t MAX_PREVIEW_BYTES = 4096;

}

bool begin() {
    mounted = false;
    usingSd = false;

    if (!board::SD_ENABLED) {
        Serial.println("[STORAGE] DISABLED");
        return false;
    }

    spi_bus::initialize();

    if (SD.begin(board::SD_CS, SPI, SD_SPI_FREQUENCY)) {
        mounted = true;
        usingSd = true;
        Serial.printf("[STORAGE] MICROSD: %llu bytes\n",
            (unsigned long long)SD.totalBytes());
    }
#if defined(KUSB_ENABLE_FLASH_STORAGE) && !defined(KUSB_WOKWI)
    else {
        // Dedicated HW06 test environment only. Initial LittleFS setup may
        // format its SPIFFS/LittleFS data partition on a fresh board.
        // It does NOT erase the application firmware or the NVS partition.
        if (LittleFS.begin(true)) {
            mounted = true;
            Serial.printf("[STORAGE] INTERNAL FLASH: %llu bytes\n",
                (unsigned long long)LittleFS.totalBytes());
        }
    }
#endif

    if (!mounted) {
        Serial.println("[STORAGE] NO FILESYSTEM");
        return false;
    }

    fs::FS& disk = filesystem();
    if (!disk.exists("/scripts") && !disk.mkdir("/scripts")) {
        Serial.println("[STORAGE] FAILED TO CREATE /scripts");
        mounted = false;
        return false;
    }
    if (!disk.exists("/deleted") && !disk.mkdir("/deleted")) {
        Serial.println("[STORAGE] FAILED TO CREATE /deleted");
        mounted = false;
        return false;
    }
    Serial.printf("[STORAGE] READY: %s\n", mediumName());
    return true;
}

bool ready() { return mounted; }

bool isMicroSd() { return mounted && usingSd; }

const char* mediumName() {
    if (!mounted) return "NONE";
    return usingSd ? "SD" : "FLASH";
}

fs::FS& filesystem() {
#if defined(KUSB_ENABLE_FLASH_STORAGE) && !defined(KUSB_WOKWI)
    if (!usingSd) return LittleFS;
#endif
    return SD;
}

void printStatus() {
    Serial.print("[SD] STATUS: ");
    Serial.println(mounted ? mediumName() : "NOT READY");
}

void listScripts() {
    if (!mounted) {
        Serial.println("[SD] ERROR: NOT READY");
        return;
    }

    File directory = filesystem().open("/scripts");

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

    File file = filesystem().open(path, FILE_READ);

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



bool loadScript(
    const String& filename,
    String& content,
    String& error
) {
    content = "";
    error = "";

    if (!mounted) {
        error = "SD not ready";
        return false;
    }

    // Independently validate the filename before opening.
    if (
        filename.isEmpty() ||
        filename.length() > 40 ||
        (
            !filename.endsWith(".duck") &&
            !filename.endsWith(".txt")
        )
    ) {
        error = "Invalid filename";
        return false;
    }

    for (size_t i = 0; i < filename.length(); ++i) {
        const char c = filename[i];

        const bool allowed =
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '_' ||
            c == '-' ||
            c == '.';

        if (!allowed) {
            error = "Invalid filename characters";
            return false;
        }
    }

    if (
        filename.startsWith(".") ||
        filename.indexOf("..") >= 0
    ) {
        error = "Invalid filename path";
        return false;
    }

    const String path = "/scripts/" + filename;

    File file = filesystem().open(path.c_str(), FILE_READ);

    if (!file || file.isDirectory()) {
        error = "Script file unavailable";

        if (file) {
            file.close();
        }

        return false;
    }

    constexpr size_t MAX_SCRIPT_SIZE = 4096;
    const size_t fileSize = file.size();

    if (
        fileSize == 0 ||
        fileSize > MAX_SCRIPT_SIZE
    ) {
        error = "Invalid script size";
        file.close();
        return false;
    }

    if (!content.reserve(fileSize + 1)) {
        error = "Out of memory";
        file.close();
        return false;
    }

    for (size_t i = 0; i < fileSize; ++i) {
        const int value = file.read();

        if (value < 0) {
            error = "Incomplete file read";
            content = "";
            file.close();
            return false;
        }

        if (value == 0) {
            error = "Binary script data not allowed";
            content = "";
            file.close();
            return false;
        }

        content += static_cast<char>(value);
    }

    file.close();

    if (content.length() != fileSize) {
        error = "Script memory allocation failed";
        content = "";
        return false;
    }

    Serial.printf(
        "[SD] LOADED: %s (%lu bytes)\n",
        path.c_str(),
        (unsigned long)content.length()
    );

    return true;
}

// Backwards compatibility with the original RUNSD command.
bool loadExample(
    String& content,
    String& error
) {
    return loadScript(
        "hello.duck",
        content,
        error
    );
}


}
}
