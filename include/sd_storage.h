#pragma once

namespace kusb {
namespace sd_storage {

bool begin();
bool ready();

void printStatus();
void listScripts();
void readExample();

}
}