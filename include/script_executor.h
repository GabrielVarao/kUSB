#pragma once

namespace kusb {
namespace script_executor {

void initialize();

bool runDemo(bool invalidScript = false);
bool runSdDemo();

bool runSelected();

void update();
void abort();


bool isActive();

}
}