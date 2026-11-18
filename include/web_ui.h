#pragma once
#include <Arduino.h>
namespace kusb {
namespace web_ui {
void begin();
void update();
// The AP password is shown only on the physical OLED, never in the HTTP API.
bool credentialsVisible();
String credentialsFrame();
void showCredentials();
}
}
