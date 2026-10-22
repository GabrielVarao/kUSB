#pragma once

namespace kusb {
namespace script_executor {

void initialize();

bool runDemo(bool invalidScript = false);
bool runSdDemo();

void update();
void abort();


bool isActive();

}
}