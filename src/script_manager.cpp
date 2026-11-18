
#include <Arduino.h>
#include <SD.h>
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
#include <Preferences.h>
#endif

#include "script_manager.h"
#include "sd_storage.h"
#include "safety_controller.h"

namespace kusb {
namespace script_manager {

namespace {

constexpr size_t MAX_FILENAME_LENGTH = 40;
constexpr size_t MAX_SCRIPT_BYTES = 4096;

String selectedScript;

bool validFilename(const String& name) {
    if (name.isEmpty() ||
        name.length() > MAX_FILENAME_LENGTH) {
        return false;
    }

    if (name.startsWith(".") ||
        name.indexOf("..") >= 0) {
        return false;
    }

    if (!name.endsWith(".duck") &&
        !name.endsWith(".txt")) {
        return false;
    }

    for (size_t i = 0; i < name.length(); i++) {
        const char c = name[i];

        bool allowed =
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '_' ||
            c == '-' ||
            c == '.';

        if (!allowed) {
            return false;
        }
    }

    return true;
}

String makePath(const String& filename) {
    return "/scripts/" + filename;
}

}

void initialize() {
    selectedScript = "";
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    // Selection persists across USB disconnects, but ARM/RUN never does.
    if (sd_storage::ready()) {
        Preferences prefs;
        if (prefs.begin("kusb-select", true)) {
            const String previous = prefs.getString("script", "");
            prefs.end();
            if (!previous.isEmpty()) selectScript(previous);
        }
    }
#endif
    Serial.println("[SCRIPTS] MANAGER INITIALIZED");
}

void listScripts() {
    if (!sd_storage::ready()) {
        Serial.println("[SCRIPTS] SD NOT READY");
        return;
    }

    File directory = sd_storage::filesystem().open("/scripts");

    if (!directory || !directory.isDirectory()) {
        Serial.println("[SCRIPTS] DIRECTORY MISSING");

        if (directory) {
            directory.close();
        }

        return;
    }

    Serial.println("[SCRIPTS] AVAILABLE SCRIPTS:");

    size_t count = 0;
    File entry = directory.openNextFile();

    while (entry) {
        if (!entry.isDirectory()) {
            String name = String(entry.name());

            int slash = name.lastIndexOf('/');

            if (slash >= 0) {
                name = name.substring(slash + 1);
            }

            if (validFilename(name) &&
                entry.size() > 0 &&
                entry.size() <= MAX_SCRIPT_BYTES) {

                Serial.printf(
                    "[SCRIPTS] %s (%lu bytes)\n",
                    name.c_str(),
                    (unsigned long)entry.size()
                );

                count++;
            }
        }

        entry.close();
        entry = directory.openNextFile();
    }

    directory.close();

    Serial.printf(
        "[SCRIPTS] TOTAL: %lu\n",
        (unsigned long)count
    );
}

bool selectScript(const String& filename) {
    if (safety::getState() !=
        safety::State::DISARMED) {
        Serial.println(
            "[SCRIPTS] DENIED: DISARM REQUIRED"
        );
        return false;
    }

    if (!sd_storage::ready()) {
        Serial.println("[SCRIPTS] SD NOT READY");
        return false;
    }

    String name = filename;
    name.trim();

    if (!validFilename(name)) {
        Serial.println("[SCRIPTS] INVALID FILENAME");
        return false;
    }

    String path = makePath(name);

    File file = sd_storage::filesystem().open(path.c_str(), FILE_READ);

    if (!file || file.isDirectory()) {
        Serial.println("[SCRIPTS] FILE NOT FOUND");

        if (file) {
            file.close();
        }

        return false;
    }

    size_t size = file.size();
    file.close();

    if (size == 0 || size > MAX_SCRIPT_BYTES) {
        Serial.println("[SCRIPTS] INVALID FILE SIZE");
        return false;
    }

    selectedScript = name;
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    Preferences prefs;
    if (prefs.begin("kusb-select", false)) {
        prefs.putString("script", selectedScript);
        prefs.end();
    }
#endif

    Serial.print("[SCRIPTS] SELECTED: ");
    Serial.println(selectedScript);

    return true;
}

void printSelected() {
    if (selectedScript.isEmpty()) {
        Serial.println("[SCRIPTS] SELECTED: NONE");
        return;
    }

    Serial.print("[SCRIPTS] SELECTED: ");
    Serial.println(selectedScript);
}

String getSelected() {
    return selectedScript;
}

}
}
