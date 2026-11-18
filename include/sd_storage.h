#pragma once
#include <Arduino.h>
#include <FS.h>

namespace kusb {
namespace sd_storage {

bool begin();
bool ready();
fs::FS& filesystem();
bool isMicroSd();
const char* mediumName();

void printStatus();
void listScripts();
void readExample();

bool loadScript(
    const String& filename,
    String& content,
    String& error
);

// Load hello.duck into memory
// Returns false and an error messaege on failure
bool loadExample(String& content, String& error);

}
}