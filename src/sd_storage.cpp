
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

    File file = SD.open(path.c_str(), FILE_READ);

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
