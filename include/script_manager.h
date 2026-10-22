#pragma once

#include <Arduino.h>

namespace kusb {
namespace script_manager {

void initialize();

void listScripts();
bool selectScript(const String& filename);
void printSelected();

String getSelected();

}
}