
#pragma once

#include <stdint.h>

namespace kusb {
namespace safety {

enum class State : uint8_t {
    DISARMED,
    ARMED,
    RUNNING,
    ERROR
};

using ReleaseKeysCallback = void (*)();

void initialize();

void setReleaseKeysCallback(ReleaseKeysCallback callback);

bool arm();
bool startExecution();
bool finishExecution();

void disarm();
void stop();
void reportError();
bool resetError();

bool canSendHid();

State getState();
const char* getStateName();

}
}
