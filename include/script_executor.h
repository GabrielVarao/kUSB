#pragma once

namespace kusb {
namespace script_executor {

void initialize();
bool runDemo(bool invalidScript = false);
void update();
void abort();
bool isActive();

}
}