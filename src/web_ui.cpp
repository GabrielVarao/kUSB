
#include <Arduino.h>
#include "web_ui.h"

#if defined(KUSB_WOKWI) || defined(KUSB_ENABLE_REAL_WEB)

#include <WiFi.h>
#include <WebServer.h>
#include <SD.h>
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
#include <Preferences.h>
#include <esp_system.h>
#include "web_assets.h"
#endif

#include "safety_controller.h"
#include "script_executor.h"
#include "script_manager.h"
#include "sd_storage.h"
#include "script_validator.h"

namespace kusb {
namespace web_ui {

namespace {

WebServer server(80);
bool serverStarted = false;
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
String apSsid;
String apPass;
uint32_t credentialsUntil = 0;
#endif

constexpr size_t MAX_SCRIPT_BYTES = 4096;
constexpr size_t MAX_FILENAME_LENGTH = 40;
constexpr size_t MAX_LISTED_SCRIPTS = 32;
constexpr size_t MAX_SCANNED_ENTRIES = 128;

bool validFilename(const String& name) {
    if (
        name.isEmpty() ||
        name.length() > MAX_FILENAME_LENGTH ||
        name.startsWith(".") ||
        name.indexOf("..") >= 0
    ) {
        return false;
    }

    if (
        !name.endsWith(".duck") &&
        !name.endsWith(".txt")
    ) {
        return false;
    }

    for (size_t i = 0; i < name.length(); ++i) {
        char c = name[i];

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

// Serve only predefined assets.
// The browser cannot supply arbitrary filesystem paths.
void serveAsset(
    const char* path,
    const char* mimeType
) {
    if (!sd_storage::ready()) {
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
        // Flash-embedded UI works even without a card/filesystem.
        const char* embedded = web_assets::find(path);
        if (embedded) {
            server.sendHeader("Cache-Control", "no-store");
            server.send_P(200, mimeType, embedded);
            return;
        }
#endif
        server.send(503, "text/plain", "Storage unavailable");
        return;
    }

    File file = sd_storage::filesystem().open(path, FILE_READ);

    if (!file || file.isDirectory()) {
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
        if (file) file.close();
        const char* embedded = web_assets::find(path);
        if (embedded) {
            server.sendHeader("Cache-Control", "no-store");
            server.send_P(200, mimeType, embedded);
            return;
        }
#endif
        if (file) {
            file.close();
        }

        Serial.print("[WEB] ASSET MISSING: ");
        Serial.println(path);

        server.send(
            404,
            "text/plain",
            "Web asset not found"
        );
        return;
    }

    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader(
        "X-Content-Type-Options",
        "nosniff"
    );

    server.streamFile(file, mimeType);
    file.close();
}

void sendStatus() {
    const String selected =
        script_manager::getSelected();

    String json = "{";

    json += "\"state\":\"";
    json += safety::getStateName();
    json += "\",";

    json += "\"executing\":";
    json += script_executor::isActive()
        ? "true"
        : "false";
    json += ",";

    json += "\"sdReady\":";
    json += sd_storage::ready()
        ? "true"
        : "false";
    json += ",";
    json += "\"storage\":\"";
    json += sd_storage::mediumName();
    json += "\",";

    json += "\"selected\":\"";
    json += selected;
    json += "\"";

    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

void sendScripts() {
    if (!sd_storage::ready()) {
        server.send(
            503,
            "application/json",
            "{\"error\":\"SD_NOT_READY\"}"
        );
        return;
    }

    File directory = sd_storage::filesystem().open("/scripts");

    if (!directory || !directory.isDirectory()) {
        if (directory) {
            directory.close();
        }

        server.send(
            503,
            "application/json",
            "{\"error\":\"DIRECTORY_UNAVAILABLE\"}"
        );
        return;
    }

    String json = "{\"scripts\":[";
    json.reserve(3200);

    size_t listed = 0;
    size_t scanned = 0;

    File entry = directory.openNextFile();

    while (
        entry &&
        listed < MAX_LISTED_SCRIPTS &&
        scanned < MAX_SCANNED_ENTRIES
    ) {
        ++scanned;

        if (!entry.isDirectory()) {
            String name = String(entry.name());

            int slash = name.lastIndexOf('/');

            if (slash >= 0) {
                name = name.substring(slash + 1);
            }

            size_t size = entry.size();

            if (
                validFilename(name) &&
                size > 0 &&
                size <= MAX_SCRIPT_BYTES
            ) {
                if (listed > 0) {
                    json += ",";
                }

                json += "{\"name\":\"";
                json += name;
                json += "\",\"size\":";
                json += String(
                    static_cast<unsigned long>(size)
                );
                json += "}";

                ++listed;
            }
        }

        entry.close();
        entry = directory.openNextFile();
    }

    const bool truncated = static_cast<bool>(entry);

    if (entry) {
        entry.close();
    }

    directory.close();

    json += "],\"truncated\":";
    json += truncated ? "true" : "false";
    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

void sendScriptPreview() {
    if (
        safety::getState() !=
        safety::State::DISARMED
    ) {
        server.send(
            409,
            "text/plain",
            "Preview requires DISARMED state"
        );
        return;
    }

    if (!server.hasArg("name")) {
        server.send(
            400,
            "text/plain",
            "Missing filename"
        );
        return;
    }

    const String filename = server.arg("name");

    String content;
    String error;

    if (!sd_storage::loadScript(
        filename,
        content,
        error
    )) {
        server.send(
            404,
            "text/plain",
            "Preview unavailable: " + error
        );
        return;
    }

    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader(
        "X-Content-Type-Options",
        "nosniff"
    );

    server.send(
        200,
        "text/plain; charset=utf-8",
        content
    );
}

String jsonQuote(const String& input) {
    String output = "\"";

    for (size_t i = 0; i < input.length(); ++i) {
        const unsigned char c = input[i];

        if (c == '"' || c == '\\') {
            output += '\\';
            output += static_cast<char>(c);
        }
        else if (c < 32 || c > 126) {
            output += '?';
        }
        else {
            output += static_cast<char>(c);
        }
    }

    output += '"';
    return output;
}

void sendValidation() {
    if (
        safety::getState() !=
        safety::State::DISARMED
    ) {
        server.send(
            409,
            "application/json",
            "{\"error\":\"DISARM_REQUIRED\"}"
        );
        return;
    }

    if (!server.hasArg("name")) {
        server.send(
            400,
            "application/json",
            "{\"error\":\"MISSING_FILENAME\"}"
        );
        return;
    }

    String content;
    String error;

    if (!sd_storage::loadScript(
        server.arg("name"),
        content,
        error
    )) {
        server.send(
            404,
            "application/json",
            "{\"error\":\"SCRIPT_UNAVAILABLE\"}"
        );
        return;
    }

    script_validator::Result result;

    script_validator::validate(
        content,
        result
    );

    String json = "{";

    json += "\"valid\":";
    json += result.valid ? "true" : "false";

    json += ",\"lines\":";
    json += String(result.lineCount);

    json += ",\"errorLine\":";
    json += String(result.errorLine);

    json += ",\"error\":";
    json += jsonQuote(result.error);

    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader(
        "X-Content-Type-Options",
        "nosniff"
    );

    server.send(
        200,
        "application/json",
        json
    );
}


/* =========================================
   SCRIPT STUDIO - SAFE SCRIPT UPDATE
   ========================================= */

uint32_t scriptFingerprint(const String& content) {
    uint32_t hash = 2166136261UL;

    for (size_t i = 0; i < content.length(); ++i) {
        hash ^= static_cast<uint8_t>(content[i]);
        hash *= 16777619UL;
    }

    return hash;
}

String fingerprintHex(const String& content) {
    char buffer[9];

    snprintf(
        buffer,
        sizeof(buffer),
        "%08lx",
        static_cast<unsigned long>(
            scriptFingerprint(content)
        )
    );

    return String(buffer);
}

void updateExistingScript() {
    if (
        safety::getState() != safety::State::DISARMED ||
        script_executor::isActive()
    ) {
        server.send(
            409, "text/plain",
            "Updating requires DISARMED state"
        );
        return;
    }

    if (!sd_storage::ready()) {
        server.send(
            503, "text/plain", "SD not ready"
        );
        return;
    }

    const String name = server.arg("name");
    const String expected = server.arg("expected");
    const String content = server.arg("plain");

    if (!validFilename(name) || expected.length() != 8) {
        server.send(
            400, "text/plain",
            "Invalid filename or version"
        );
        return;
    }

    if (
        content.isEmpty() ||
        content.length() > MAX_SCRIPT_BYTES
    ) {
        server.send(
            413, "text/plain",
            "Invalid script size"
        );
        return;
    }

    script_validator::Result result;

    if (!script_validator::validate(content, result)) {
        server.send(
            422, "text/plain",
            "Validation failed at line " +
                String(result.errorLine) +
                ": " + result.error
        );
        return;
    }

    // Read the current SD version before overwriting.
    String previous;
    String readError;

    if (!sd_storage::loadScript(
        name, previous, readError
    )) {
        server.send(
            404, "text/plain",
            "Original script unavailable: " + readError
        );
        return;
    }

    // Prevent overwriting a newer version.
    // FNV-1a is a change-detection fingerprint,
    // not a cryptographic authentication mechanism.
    if (fingerprintHex(previous) != expected) {
        server.send(
            409, "text/plain",
            "Script changed on SD. Reload before saving."
        );
        return;
    }

    const String path = "/scripts/" + name;

    // Hidden filenames keep these internal files
    // out of the normal script library.
    const String staged =
        "/scripts/." + name + ".pending";

    const String backup =
        "/scripts/." + name + ".backup";

    // Do not destroy a backup left by an
    // interrupted previous update.
    if (sd_storage::filesystem().exists(backup)) {
        server.send(
            409, "text/plain",
            "Recovery backup exists. Check SD manually."
        );
        return;
    }

    // An abandoned staging file can be discarded
    // only when no recovery backup exists.
    if (sd_storage::filesystem().exists(staged) && !sd_storage::filesystem().remove(staged)) {
        server.send(
            500, "text/plain",
            "Could not clear old staging file"
        );
        return;
    }

    // Stage new content without touching the original.
    File file = sd_storage::filesystem().open(staged, FILE_WRITE);

    if (!file) {
        server.send(
            500, "text/plain",
            "Could not create staging file"
        );
        return;
    }

    const size_t written = file.write(
        reinterpret_cast<const uint8_t*>(
            content.c_str()
        ),
        content.length()
    );

    file.flush();
    file.close();

    if (written != content.length()) {
        sd_storage::filesystem().remove(staged);

        server.send(
            500, "text/plain",
            "Incomplete staging write"
        );
        return;
    }

    // Verify the staged bytes before replacement.
    File check = sd_storage::filesystem().open(staged, FILE_READ);

    bool verified =
        check &&
        !check.isDirectory() &&
        check.size() == content.length();

    for (
        size_t i = 0;
        verified && i < content.length();
        ++i
    ) {
        if (check.read() !=
            static_cast<uint8_t>(content[i])) {
            verified = false;
        }
    }

    if (check) {
        check.close();
    }

    if (!verified) {
        sd_storage::filesystem().remove(staged);

        server.send(
            500, "text/plain",
            "Staging verification failed"
        );
        return;
    }

    // Preserve the original before replacing it.
    if (!sd_storage::filesystem().rename(path, backup)) {
        sd_storage::filesystem().remove(staged);

        server.send(
            500, "text/plain",
            "Could not back up original"
        );
        return;
    }

    if (!sd_storage::filesystem().rename(staged, path)) {
        // Attempt to restore the original.
        const bool restored =
            sd_storage::filesystem().rename(backup, path);

        Serial.println(
            restored
                ? "[STUDIO] ROLLBACK SUCCESS"
                : "[STUDIO] ROLLBACK FAILED"
        );

        server.send(
            500, "text/plain",
            restored
                ? "Update failed. Original restored."
                : "Update failed. Manual SD recovery required."
        );
        return;
    }

    // The new file is now in place.
    if (!sd_storage::filesystem().remove(backup)) {
        Serial.println(
            "[STUDIO] WARNING: BACKUP CLEANUP FAILED"
        );
    }

    Serial.println("[STUDIO] UPDATED: " + path);

    server.send(
        200, "text/plain",
        "Updated " + path
    );
}


/* =========================================
   SCRIPT STUDIO - RENAME SCRIPT
   ========================================= */

void renameExistingScript() {
    if (
        safety::getState() != safety::State::DISARMED ||
        script_executor::isActive()
    ) {
        server.send(
            409,
            "text/plain",
            "Renaming requires DISARMED state"
        );
        return;
    }

    if (!sd_storage::ready()) {
        server.send(
            503,
            "text/plain",
            "SD not ready"
        );
        return;
    }

    if (
        !server.hasArg("old") ||
        !server.hasArg("new") ||
        !server.hasArg("expected")
    ) {
        server.send(
            400,
            "text/plain",
            "Missing rename parameters"
        );
        return;
    }

    const String oldName = server.arg("old");
    const String newName = server.arg("new");
    const String expected = server.arg("expected");

    if (
        !validFilename(oldName) ||
        !validFilename(newName) ||
        oldName == newName
    ) {
        server.send(
            400,
            "text/plain",
            "Invalid rename request"
        );
        return;
    }

    // Prevent renaming the currently selected script.
    if (script_manager::getSelected() == oldName) {
        server.send(
            409,
            "text/plain",
            "Cannot rename selected script. Select another script first."
        );
        return;
    }

    if (expected.length() != 8) {
        server.send(
            400,
            "text/plain",
            "Invalid script version"
        );
        return;
    }

    // Check that the source has not changed.
    String content;
    String error;

    if (!sd_storage::loadScript(
        oldName, content, error
    )) {
        server.send(
            404,
            "text/plain",
            "Source script unavailable: " + error
        );
        return;
    }

    if (fingerprintHex(content) != expected) {
        server.send(
            409,
            "text/plain",
            "Script changed on SD. Reload before renaming."
        );
        return;
    }

    const String oldPath = "/scripts/" + oldName;
    const String newPath = "/scripts/" + newName;

    // Never overwrite an existing script.
    if (sd_storage::filesystem().exists(newPath.c_str())) {
        server.send(
            409,
            "text/plain",
            "Destination filename already exists"
        );
        return;
    }

    if (!sd_storage::filesystem().rename(
        oldPath.c_str(),
        newPath.c_str()
    )) {
        server.send(
            500,
            "text/plain",
            "SD rename failed"
        );
        return;
    }

    Serial.println(
        "[STUDIO] RENAMED: " +
        oldName + " -> " + newName
    );

    server.send(
        200,
        "text/plain",
        "Renamed to " + newName
    );
}


/* =========================================
   SCRIPT STUDIO - DUPLICATE SCRIPT
   ========================================= */

void duplicateExistingScript() {
    if (
        safety::getState() != safety::State::DISARMED ||
        script_executor::isActive()
    ) {
        server.send(
            409, "text/plain",
            "Duplicating requires DISARMED state"
        );
        return;
    }

    if (!sd_storage::ready()) {
        server.send(
            503, "text/plain", "SD not ready"
        );
        return;
    }

    const String source = server.arg("source");
    const String target = server.arg("target");
    const String expected = server.arg("expected");

    if (
        !validFilename(source) ||
        !validFilename(target) ||
        source == target ||
        expected.length() != 8
    ) {
        server.send(
            400, "text/plain",
            "Invalid duplicate request"
        );
        return;
    }

    String content;
    String error;

    if (!sd_storage::loadScript(
        source, content, error
    )) {
        server.send(
            404, "text/plain",
            "Source unavailable: " + error
        );
        return;
    }

    // Refuse to copy a source that changed
    // since it was loaded into the editor.
    if (fingerprintHex(content) != expected) {
        server.send(
            409, "text/plain",
            "Source changed. Reload before duplicating."
        );
        return;
    }

    const String path = "/scripts/" + target;

    if (sd_storage::filesystem().exists(path)) {
        server.send(
            409, "text/plain",
            "Destination already exists"
        );
        return;
    }

    File file = sd_storage::filesystem().open(path, FILE_WRITE);

    if (!file) {
        server.send(
            500, "text/plain",
            "Could not create duplicate"
        );
        return;
    }

    const size_t written = file.write(
        reinterpret_cast<const uint8_t*>(
            content.c_str()
        ),
        content.length()
    );

    file.flush();
    file.close();

    if (written != content.length()) {
        sd_storage::filesystem().remove(path);

        server.send(
            500, "text/plain",
            "Incomplete duplicate"
        );
        return;
    }

    // Verify every copied byte.
    File check = sd_storage::filesystem().open(path, FILE_READ);

    bool verified =
        check &&
        !check.isDirectory() &&
        check.size() == content.length();

    for (
        size_t i = 0;
        verified && i < content.length();
        ++i
    ) {
        if (
            check.read() !=
            static_cast<uint8_t>(content[i])
        ) {
            verified = false;
        }
    }

    if (check) {
        check.close();
    }

    if (!verified) {
        sd_storage::filesystem().remove(path);

        server.send(
            500, "text/plain",
            "Duplicate verification failed"
        );
        return;
    }

    Serial.println(
        "[STUDIO] DUPLICATED: " +
        source + " -> " + target
    );

    server.send(
        201, "text/plain",
        "Duplicated to " + target
    );
}


/* =========================================
   SCRIPT STUDIO - RECOVERABLE DELETE
   ========================================= */

void deleteExistingScript() {
    if (
        safety::getState() != safety::State::DISARMED ||
        script_executor::isActive()
    ) {
        server.send(
            409, "text/plain",
            "Deleting requires DISARMED state"
        );
        return;
    }

    if (!sd_storage::ready()) {
        server.send(
            503, "text/plain",
            "SD not ready"
        );
        return;
    }

    if (
        !server.hasArg("name") ||
        !server.hasArg("expected")
    ) {
        server.send(
            400, "text/plain",
            "Missing delete parameters"
        );
        return;
    }

    const String name = server.arg("name");
    const String expected = server.arg("expected");

    if (
        !validFilename(name) ||
        expected.length() != 8
    ) {
        server.send(
            400, "text/plain",
            "Invalid delete request"
        );
        return;
    }

    // Never delete a script currently selected
    // for execution.
    if (script_manager::getSelected() == name) {
        server.send(
            409, "text/plain",
            "Cannot delete selected script"
        );
        return;
    }

    String content;
    String error;

    if (!sd_storage::loadScript(
        name, content, error
    )) {
        server.send(
            404, "text/plain",
            "Script unavailable: " + error
        );
        return;
    }

    // Check that the file hasn't changed
    // since it was loaded into Script Studio.
    if (fingerprintHex(content) != expected) {
        server.send(
            409, "text/plain",
            "Script changed. Reload before deleting."
        );
        return;
    }

    // Create the recovery directory if needed.
    if (!sd_storage::filesystem().exists("/deleted")) {
        if (!sd_storage::filesystem().mkdir("/deleted")) {
            server.send(
                500, "text/plain",
                "Could not create recovery directory"
            );
            return;
        }
    }

    File recoveryDir = sd_storage::filesystem().open("/deleted");

    if (!recoveryDir || !recoveryDir.isDirectory()) {
        if (recoveryDir) {
            recoveryDir.close();
        }

        server.send(
            500, "text/plain",
            "Recovery directory unavailable"
        );
        return;
    }

    recoveryDir.close();

    const String source = "/scripts/" + name;
    const String destination = "/deleted/" + name;

    // Never overwrite an existing recovery copy.
    if (sd_storage::filesystem().exists(destination.c_str())) {
        server.send(
            409, "text/plain",
            "Recovery copy already exists"
        );
        return;
    }

    // Rename within the same SD filesystem.
    // No permanent file removal is performed.
    if (!sd_storage::filesystem().rename(
        source.c_str(),
        destination.c_str()
    )) {
        server.send(
            500, "text/plain",
            "Could not move script to recovery"
        );
        return;
    }

    Serial.println(
        "[STUDIO] DELETED TO RECOVERY: " +
        source + " -> " + destination
    );

    server.send(
        200, "text/plain",
        "Moved to recovery: " + name
    );
}




/* =========================================
   SCRIPT STUDIO - RECOVERY LIBRARY
   ========================================= */

void sendDeletedScripts() {
    if (
        safety::getState() != safety::State::DISARMED ||
        script_executor::isActive()
    ) {
        server.send(
            409,
            "application/json",
            "{\"error\":\"DISARM_REQUIRED\"}"
        );
        return;
    }

    if (!sd_storage::ready()) {
        server.send(
            503,
            "application/json",
            "{\"error\":\"SD_NOT_READY\"}"
        );
        return;
    }

    File directory = sd_storage::filesystem().open("/deleted");

    if (!directory) {
        // No files have been deleted yet.
        server.send(
            200,
            "application/json",
            "{\"scripts\":[],\"truncated\":false}"
        );
        return;
    }

    if (!directory.isDirectory()) {
        directory.close();

        server.send(
            500,
            "application/json",
            "{\"error\":\"INVALID_RECOVERY_DIRECTORY\"}"
        );
        return;
    }

    String json = "{\"scripts\":[";

    size_t listed = 0;
    size_t scanned = 0;

    File entry = directory.openNextFile();

    while (
        entry &&
        listed < MAX_LISTED_SCRIPTS &&
        scanned < MAX_SCANNED_ENTRIES
    ) {
        ++scanned;

        if (!entry.isDirectory()) {
            String name = String(entry.name());

            int slash = name.lastIndexOf('/');

            if (slash >= 0) {
                name = name.substring(slash + 1);
            }

            const size_t size = entry.size();

            if (
                validFilename(name) &&
                size > 0 &&
                size <= MAX_SCRIPT_BYTES
            ) {
                if (listed > 0) {
                    json += ",";
                }

                json += "{\"name\":\"";
                json += name;
                json += "\",\"size\":";
                json += String(
                    static_cast<unsigned long>(size)
                );
                json += "}";

                ++listed;
            }
        }

        entry.close();
        entry = directory.openNextFile();
    }

    const bool truncated = static_cast<bool>(entry);

    if (entry) {
        entry.close();
    }

    directory.close();

    json += "],\"truncated\":";
    json += truncated ? "true" : "false";
    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

/* =========================================
   SCRIPT STUDIO - RESTORE DELETED SCRIPT
   ========================================= */

void restoreDeletedScript() {
    if (
        safety::getState() != safety::State::DISARMED ||
        script_executor::isActive()
    ) {
        server.send(
            409,
            "text/plain",
            "Restoring requires DISARMED state"
        );
        return;
    }

    if (!sd_storage::ready()) {
        server.send(
            503,
            "text/plain",
            "SD not ready"
        );
        return;
    }

    if (!server.hasArg("name")) {
        server.send(
            400,
            "text/plain",
            "Missing filename"
        );
        return;
    }

    const String name = server.arg("name");

    if (!validFilename(name)) {
        server.send(
            400,
            "text/plain",
            "Invalid filename"
        );
        return;
    }

    const String source = "/deleted/" + name;
    const String destination = "/scripts/" + name;

    // Never overwrite an existing script.
    if (sd_storage::filesystem().exists(destination.c_str())) {
        server.send(
            409,
            "text/plain",
            "A script with this filename already exists"
        );
        return;
    }

    File file = sd_storage::filesystem().open(source.c_str(), FILE_READ);

    if (!file || file.isDirectory()) {
        if (file) {
            file.close();
        }

        server.send(
            404,
            "text/plain",
            "Recovery file not found"
        );
        return;
    }

    const size_t size = file.size();

    if (size == 0 || size > MAX_SCRIPT_BYTES) {
        file.close();

        server.send(
            413,
            "text/plain",
            "Invalid recovery file size"
        );
        return;
    }

    String content;

    if (!content.reserve(size)) {
        file.close();

        server.send(
            500,
            "text/plain",
            "Insufficient memory"
        );
        return;
    }

    while (file.available()) {
        const int value = file.read();

        if (value < 0) {
            break;
        }

        content += static_cast<char>(value);
    }

    file.close();

    if (content.length() != size) {
        server.send(
            500,
            "text/plain",
            "Could not read complete recovery file"
        );
        return;
    }

    // Validate the recovered script.
    script_validator::Result result;

    if (!script_validator::validate(content, result)) {
        server.send(
            422,
            "text/plain",
            "Recovery validation failed at line " +
                String(result.errorLine) +
                ": " + result.error
        );
        return;
    }

    // Restore the script into the active library.
    if (!sd_storage::filesystem().rename(
        source.c_str(),
        destination.c_str()
    )) {
        server.send(
            500,
            "text/plain",
            "SD restore failed"
        );
        return;
    }

    Serial.println(
        "[STUDIO] RESTORED: " +
        source + " -> " + destination
    );

    server.send(
        200,
        "text/plain",
        "Restored " + name
    );
}


} // namespace

void begin() {
    Serial.println("[WEB] INITIALIZING");

    server.on("/", HTTP_GET, []() {
        serveAsset(
            "/www/index.html",
            "text/html; charset=utf-8"
        );
    });

    server.on("/style.css", HTTP_GET, []() {
        serveAsset(
            "/www/style.css",
            "text/css; charset=utf-8"
        );
    });

    server.on("/app.js", HTTP_GET, []() {
        serveAsset(
            "/www/app.js",
            "application/javascript; charset=utf-8"
        );
    });

    server.on(
        "/api/status",
        HTTP_GET,
        sendStatus
    );

    server.on(
        "/api/scripts",
        HTTP_GET,
        sendScripts
    );

    server.on(
        "/api/script",
        HTTP_GET,
        sendScriptPreview
    );
    
    server.on(
        "/api/validate",
        HTTP_GET,
        sendValidation
    );

    server.on("/api/script/save", HTTP_POST, []() {

        // Only allow saving when DISARMED
        if (
            safety::getState() != safety::State::DISARMED ||
            script_executor::isActive()
        ) {
            server.send(
                409,
                "text/plain",
                "Saving requires DISARMED state"
            );
            return;
        }

        // Check SD availability
        if (!sd_storage::ready()) {
            server.send(
                503,
                "text/plain",
                "SD not ready"
            );
            return;
        }

        // Read the filename from the request
        String name = server.arg("name");

        // Reuse our existing filename validator
        if (!validFilename(name)) {
            server.send(
                400,
                "text/plain",
                "Invalid filename"
            );
            return;
        }

        // Read script contents.
        String content = server.arg("plain");

        if(
            content.isEmpty() ||
            content.length() > MAX_SCRIPT_BYTES
        ) {
            server.send(
                413,
                "text/plain",
                "Invalid script size"
            );
            return;
        }

        //Validate script using our firmware parser
        script_validator::Result result;

        if (!script_validator::validate(content, result)) {
            server.send(
                422,
                "text/plain",
                "Validation failed at line " +
                    String(result.errorLine) +
                    ": " + result.error
            );
            return;
        }

        // Only allow writing inside /script/
        String path = "/scripts/" + name;

        // Prevent overwritting an existing script
        if (sd_storage::filesystem().exists(path)) {
            server.send(
                409,
                "text/plain",
                "Script already exists"
            );
            return;
        }

        // Create the new script file.
        File file = sd_storage::filesystem().open(path, FILE_WRITE);

        if (!file) {
            server.send(
                500,
                "text/plain",
                "Could not create script"
            );
            return;
        }

        size_t written = file.write(
            reinterpret_cast<const uint8_t*>(
                content.c_str()
            ),
            content.length()
        );

        file.flush();
        file.close();

        // Remove incoplete fiiles
        if (written != content.length()) {
            sd_storage::filesystem().remove(path);

            server.send(
                500,
                "text/plain",
                "Incomplete write"
            );
            return;
        }

        Serial.println("[STUDIO] SAVED: " + path);

        server.send(
            201,
            "text/plain",
            "Saved to " + path
        );
    });

    server.on(
        "/api/script/update",
        HTTP_POST,
        updateExistingScript
    );

    server.on(
        "/api/script/rename",
        HTTP_POST,
        renameExistingScript
    );

    server.on(
        "/api/script/duplicate",
        HTTP_POST,
        duplicateExistingScript
    );

    server.on(
        "/api/script/delete",
        HTTP_POST,
        deleteExistingScript
    );

    server.on(
        "/api/deleted",
        HTTP_GET,
        sendDeletedScripts
    );

    server.on(
        "/api/script/restore",
        HTTP_POST,
        restoreDeletedScript
    );

#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    // Selecting a file from Studio never arms or executes it.
    server.on("/api/script/select", HTTP_POST, []() {
        if (safety::getState() != safety::State::DISARMED ||
            script_executor::isActive()) {
            server.send(409, "text/plain", "DISARMED state required");
            return;
        }
        const String name = server.arg("name");
        if (!validFilename(name)) {
            server.send(400, "text/plain", "Invalid filename");
            return;
        }
        String source, error;
        if (!sd_storage::loadScript(name, source, error)) {
            server.send(404, "text/plain", "Cannot read selected script");
            return;
        }
        script_validator::Result result;
        if (!script_validator::validate(source, result)) {
            server.send(422, "text/plain", "Script validation failed");
            return;
        }
        if (!script_manager::selectScript(name)) {
            server.send(409, "text/plain", "Selection failed");
            return;
        }
        sendStatus();
    });
#endif

    server.onNotFound([]() {
        server.send(
            404,
            "text/plain",
            "Not Found"
        );
    });

#ifdef KUSB_WOKWI
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin("Wokwi-GUEST", "", 6);
    Serial.println("[WEB] CONNECTING TO WOKWI-GUEST");
#else
    const uint64_t mac = ESP.getEfuseMac();
    char suffix[7];
    snprintf(suffix, sizeof(suffix), "%06lX",
             static_cast<unsigned long>(mac & 0xFFFFFFUL));
    apSsid = "kUSB-" + String(suffix);
    // Start RF before generating a new passphrase so hardware RNG has
    // the radio entropy source available.
    WiFi.mode(WIFI_AP_STA);
    Preferences prefs;
    if (prefs.begin("kusb-ap", false)) {
        apPass = prefs.getString("pass", "");

        const String newPassword = "kUSB2026Test";

        if (apPass != newPassword) {
            apPass = newPassword;
            prefs.putString("pass", apPass);
        }
        prefs.end();
    }
    if (apPass.length() < 12) {
        Serial.println("[WEB] AP PASSWORD GENERATION FAILED");
        return;
    }
    WiFi.softAPConfig(
        IPAddress(192,168,4,1),
        IPAddress(192,168,4,1),
        IPAddress(255,255,255,0));
    if (!WiFi.softAP(apSsid.c_str(), apPass.c_str(), 6, false, 2)) {
        Serial.println("[WEB] AP START FAILED");
        return;
    }

    const char* hotspotSSID = "Gabuuu";
    const char* hotspotPassword = "123456789";


    WiFi.setAutoReconnect(true);
    WiFi.begin(hotspotSSID, hotspotPassword);

    const unsigned long start = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - start < 10000) {
        delay(100);
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WEB] CONNECTED TO HOTSPOT: ");
        Serial.println(hotspotSSID);
        Serial.print("[WEB] IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("[WEB] HOTSPOT CONNECTION FAILED");
    }
    server.begin();
    serverStarted = true;
    credentialsUntil = millis() + 30000;
    Serial.printf("[WEB] AP READY: %s / 192.168.4.1\n", apSsid.c_str());
#endif
}

void update() {
#ifdef KUSB_WOKWI
    if (WiFi.status() != WL_CONNECTED) {
        if (serverStarted) {
            server.stop();
            serverStarted = false;
            Serial.println("[WEB] DISCONNECTED");
        }
        return;
    }
    if (!serverStarted) {
        server.begin();
        serverStarted = true;
        Serial.print("[WEB] IP: ");
        Serial.println(WiFi.localIP());
    }
#endif
    if (serverStarted) server.handleClient();
}

bool credentialsVisible() {
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    return serverStarted &&
        static_cast<int32_t>(credentialsUntil - millis()) > 0;
#else
    return false;
#endif
}


String credentialsFrame() {
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    if (!serverStarted) {
        return "WEB SERVER OFFLINE";
    }

    if (WiFi.status() == WL_CONNECTED) {
        return String("kUSB HOTSPOT: OK\n") +
               "IP: " + WiFi.localIP().toString() +
               "\nOPEN IP IN BROWSER\n" +
               apSsid;
    }

    return String("HOTSPOT: OFFLINE\n") +
           apSsid +
           "\nPASS: " + apPass +
           "\n192.168.4.1";
#else
    return "";
#endif
}

void showCredentials() {
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
    if (serverStarted) {
        credentialsUntil = millis() + 30000;
    }
#endif
}

} // namespace web_ui
} // namespace kusb

#else

namespace kusb {
namespace web_ui {

void begin() {
    Serial.println("[WEB] DISABLED");
}

void update() {}
bool credentialsVisible() { return false; }
String credentialsFrame() { return ""; }
void showCredentials() {}

}
}

#endif
