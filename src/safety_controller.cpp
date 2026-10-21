
#include "safety_controller.h"

namespace kusb {
namespace safety {

namespace {

State currentState = State::DISARMED;

ReleaseKeysCallback releaseKeysCallback = nullptr;

void releaseKeys() {
    if (releaseKeysCallback != nullptr) {
        releaseKeysCallback();
    }
}

}

void initialize() {
    currentState = State::DISARMED;
    releaseKeys();
}

void setReleaseKeysCallback(ReleaseKeysCallback callback) {
    releaseKeysCallback = callback;
}

bool arm() {
    if (currentState != State::DISARMED) {
        return false;
    }

    currentState = State::ARMED;
    return true;
}

bool startExecution() {
    if (currentState != State::ARMED) {
        return false;
    }

    currentState = State::RUNNING;
    return true;
}

bool finishExecution() {
    if (currentState != State::RUNNING) {
        return false;
    }

    currentState = State::DISARMED;
    releaseKeys();
    return true;
}

void disarm() {
    stop();
}

void stop() {
    currentState = State::DISARMED;
    releaseKeys();
}

void reportError() {
    currentState = State::ERROR;
    releaseKeys();
}

bool resetError() {
    if (currentState != State::ERROR) {
        return false;
    }

    currentState = State::DISARMED;
    releaseKeys();
    return true;
}

bool canSendHid() {
    return currentState == State::RUNNING;
}

State getState() {
    return currentState;
}

const char* getStateName() {
    switch (currentState) {
        case State::DISARMED:
            return "DISARMED";

        case State::ARMED:
            return "ARMED";

        case State::RUNNING:
            return "RUNNING";

        case State::ERROR:
            return "ERROR";

        default:
            return "UNKNOWN";
    }
}

}
}
