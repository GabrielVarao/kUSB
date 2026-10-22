#pragma once

namespace kusb {
namespace sd_storage {

bool begin();
bool ready();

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