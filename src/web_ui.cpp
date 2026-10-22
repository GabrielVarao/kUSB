
#include <Arduino.h>
#include "web_ui.h"

#ifdef KUSB_WOKWI

#include <WiFi.h>
#include <WebServer.h>
#include <SD.h>

#include "board_config.h"
#include "safety_controller.h"
#include "script_executor.h"
#include "script_manager.h"
#include "sd_storage.h"

namespace kusb {
namespace web_ui {

namespace {

WebServer server(80);
bool serverStarted = false;

constexpr size_t MAX_SCRIPT_BYTES = 4096;
constexpr size_t MAX_FILENAME_LENGTH = 40;
constexpr size_t MAX_LISTED_SCRIPTS = 32;
constexpr size_t MAX_SCANNED_ENTRIES = 128;

const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>kUSB // Device Monitor</title>

<style>
:root {
  color-scheme: dark;
  --bg: #191d20;
  --panel: #252b2e;
  --border: #3b4245;
  --text: #e1e4e2;
  --muted: #969e9d;
  --accent: #df9852;
}

* { box-sizing: border-box; }

body {
  margin: 0;
  background: var(--bg);
  color: var(--text);
  font-family: Consolas, "Segoe UI", monospace;
}

main {
  max-width: 850px;
  margin: 50px auto;
  padding: 0 22px;
}

header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  padding-bottom: 20px;
  border-bottom: 1px solid var(--border);
}

.logo {
  font-size: 28px;
  font-weight: 800;
  letter-spacing: -2px;
}

.logo span { color: var(--accent); }

.connection {
  color: var(--accent);
  font-size: 13px;
}

.subtitle {
  margin: 10px 0 32px;
  color: var(--muted);
  font-size: 12px;
}

.label {
  color: var(--muted);
  font-size: 11px;
  letter-spacing: 1.3px;
}

.grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 12px;
}

.panel {
  background: var(--panel);
  border: 1px solid var(--border);
  padding: 22px;
  min-width: 0;
}

.value {
  margin-top: 14px;
  font-size: 21px;
  overflow-wrap: anywhere;
}

.section-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin: 38px 0 14px;
}

.section-title {
  font-size: 14px;
  font-weight: bold;
  letter-spacing: 1px;
}

.section-count {
  font-size: 12px;
  color: var(--muted);
}

.script-list {
  border: 1px solid var(--border);
}

.script-row {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 16px;
  padding: 17px 20px;
  background: var(--panel);
  border-bottom: 1px solid var(--border);
  border-left: 3px solid transparent;
}

.script-row:last-child {
  border-bottom: none;
}

.script-row.selected {
  border-left-color: var(--accent);
  background: #2e302d;
}

.script-name {
  font-size: 14px;
  overflow-wrap: anywhere;
}

.script-size {
  font-size: 12px;
  color: var(--muted);
  white-space: nowrap;
}

.empty {
  padding: 24px;
  color: var(--muted);
  font-size: 13px;
}

footer {
  margin-top: 30px;
  color: var(--muted);
  font-size: 11px;
  line-height: 1.9;
}

.script-row {
  width: 100%;
  color: var(--text);
  font: inherit;
  text-align: left;
  cursor: pointer;
}

.script-row:hover {
  background: #30373a;
}

.script-row:focus-visible {
  outline: 2px solid var(--accent);
  outline-offset: -2px;
}

.preview-code {
  margin: 18px 0 0;
  padding: 16px;
  background: #1b2022;
  border: 1px solid var(--border);
  color: var(--text);
  font-family: Consolas, monospace;
  font-size: 12px;
  line-height: 1.8;
  white-space: pre-wrap;
  overflow-wrap: anywhere;
}

/* Reset native button appearance */
.script-row {
    appearance: none;
    width: 100%;
    border: 0;
    border-bottom: 1px solid var(--border);
    border-left: 3px solid transparent;
    border-radius: 0;
    background: var(--panel);
    color: var(--text);
    font: inherit;
    text-align: left;
    cursor: pointer;
}

.script-row:last-child {
    border-bottom: none;
}

.script-row.selected {
    border-left-color: var(--accent);
    background: #2e302d;
}

.script-row:hover {
    background: #30373a;
}

.script-row:focus-visible {
    outline: 2px solid var(--accent);
    outline-offset: -2px;
}

@media (max-width: 560px) {
  .grid { grid-template-columns: 1fr; }
  main { margin-top: 25px; }
}
</style>
</head>

<body>
<main>

<header>
  <div class="logo">k<span>USB</span></div>
  <div id="connection" class="connection">
    CONNECTING
  </div>
</header>

<div class="subtitle">
  EMBEDDED CONTROL SYSTEM / DEVICE MONITOR / 0.1.0-dev
</div>

<div class="grid">
  <section class="panel">
    <div class="label">SAFETY STATE</div>
    <div id="state" class="value">--</div>
  </section>

  <section class="panel">
    <div class="label">SCRIPT EXECUTOR</div>
    <div id="executor" class="value">--</div>
  </section>

  <section class="panel">
    <div class="label">MICROSD STORAGE</div>
    <div id="sd" class="value">--</div>
  </section>

  <section class="panel">
    <div class="label">SELECTED SCRIPT</div>
    <div id="selected" class="value">--</div>
  </section>
</div>

<div class="section-header">
  <div class="section-title">SCRIPT LIBRARY</div>
  <div id="script-count" class="section-count">
    LOADING
  </div>
</div>

<div id="script-list" class="script-list">
  <div class="empty">Reading microSD...</div>
</div>
<div class="section-header">
  <div class="section-title">
    SCRIPT PREVIEW
  </div>
  <div class="section-count">
    READ ONLY
  </div>
</div>

<div class="panel">
  <div id="preview-filename" class="label">
    NO FILE OPEN
  </div>

  <pre id="script-preview" class="preview-code">Select a file above to preview its contents.</pre>
</div>

<footer>
  SIMULATION MODE // USB HID DISABLED<br>
  READ-ONLY INTERFACE // NO REMOTE EXECUTION<br>
  DEVICE STATUS: 1.5S REFRESH // LIBRARY: 5S REFRESH
</footer>

</main>

<script>
let currentSelected = '';

function highlightSelected() {
  document.querySelectorAll('.script-row').forEach(row => {
    row.classList.toggle(
      'selected',
      row.dataset.name === currentSelected
    );
  });
}

async function refreshStatus() {
  try {
    const response = await fetch('/api/status', {
      cache: 'no-store'
    });

    if (!response.ok) {
      throw new Error('Status unavailable');
    }

    const data = await response.json();

    document.getElementById('connection').textContent =
      'CONNECTED';

    document.getElementById('state').textContent =
      data.state;

    document.getElementById('executor').textContent =
      data.executing ? 'RUNNING' : 'IDLE';

    document.getElementById('sd').textContent =
      data.sdReady ? 'READY' : 'UNAVAILABLE';

    currentSelected = data.selected || '';

    document.getElementById('selected').textContent =
      currentSelected || 'NONE';

    highlightSelected();

  } catch (error) {
    document.getElementById('connection').textContent =
      'DISCONNECTED';
  }
}

async function refreshScripts() {
  const list = document.getElementById('script-list');
  const count = document.getElementById('script-count');

  try {
    const response = await fetch('/api/scripts', {
      cache: 'no-store'
    });

    if (!response.ok) {
      throw new Error('Script library unavailable');
    }

    const data = await response.json();

    if (!Array.isArray(data.scripts)) {
      throw new Error('Invalid API response');
    }

    list.replaceChildren();

    count.textContent =
      data.scripts.length +
      (data.truncated ? '+ SCRIPTS' : ' SCRIPTS');

    if (data.scripts.length === 0) {
      const empty = document.createElement('div');
      empty.className = 'empty';
      empty.textContent = 'No scripts found';
      list.appendChild(empty);
      return;
    }

    for (const script of data.scripts) {
      const row = document.createElement('button');
      row.type = 'button';
      row.className = 'script-row';
      row.dataset.name = script.name;

      row.addEventListener('click', () => {
        previewScript(script.name)
      });

      const name = document.createElement('span');
      name.className = 'script-name';
      name.textContent = script.name;

      const size = document.createElement('soan');
      size.className = 'script-size';
      size.textContent = script.size + ' B';

      row.appendChild(name);
      row.appendChild(size);
      list.appendChild(row);
    }

    highlightSelected();

  } catch (error) {
    count.textContent = 'ERROR';
    list.replaceChildren();

    const message = document.createElement('div');
    message.className = 'empty';
    message.textContent = 'Unable to read script library';
    list.appendChild(message);
  }
}


let previewRequestId = 0;

async function previewScript(filename) {
  const requestId = ++previewRequestId;

  const filenameElement =
    document.getElementById('preview-filename');

  const previewElement =
    document.getElementById('script-preview');

  filenameElement.textContent = filename;
  previewElement.textContent = 'Loading script...';

  try {
    const url =
      '/api/script?name=' +
      encodeURIComponent(filename);

    const response = await fetch(url, {
      cache: 'no-store'
    });

    const content = await response.text();

    if (requestId !== previewRequestId) {
      return;
    }

    if (!response.ok) {
      throw new Error(content);
    }

    // textContent prevents scripts from injecting HTML.
    previewElement.textContent = content;

  } catch (error) {
    if (requestId !== previewRequestId) {
      return;
    }

    previewElement.textContent =
      'Preview error: ' + error.message;
  }
}


refreshStatus();
refreshScripts();

setInterval(refreshStatus, 1500);
setInterval(refreshScripts, 5000);
</script>

</body>
</html>
)HTML";

// Filenames must follow the same rules as Script Manager.
bool validFilename(const String& name) {
    if (
        name.isEmpty() ||
        name.length() > MAX_FILENAME_LENGTH ||
        name.startsWith(".") ||
        name.indexOf("..") >= 0
    ) {
        return false;
    }

    if (
        !name.endsWith(".duck") &&
        !name.endsWith(".txt")
    ) {
        return false;
    }

    for (size_t i = 0; i < name.length(); ++i) {
        char c = name[i];

        bool allowed =
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '_' ||
            c == '-' ||
            c == '.';

        if (!allowed) {
            return false;
        }
    }

    return true;
}

void sendStatus() {
    String selected = script_manager::getSelected();

    String json = "{";

    json += "\"state\":\"";
    json += safety::getStateName();
    json += "\",";

    json += "\"executing\":";
    json += script_executor::isActive() ? "true" : "false";
    json += ",";

    json += "\"sdReady\":";
    json += sd_storage::ready() ? "true" : "false";
    json += ",";

    json += "\"selected\":\"";
    json += selected;
    json += "\"";

    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

void sendScripts() {
    if (!sd_storage::ready()) {
        server.send(
            503,
            "application/json",
            "{\"error\":\"SD_NOT_READY\"}"
        );
        return;
    }

    File directory = SD.open("/scripts");

    if (!directory || !directory.isDirectory()) {
        if (directory) {
            directory.close();
        }

        server.send(
            503,
            "application/json",
            "{\"error\":\"DIRECTORY_UNAVAILABLE\"}"
        );
        return;
    }

    String json = "{\"scripts\":[";
    json.reserve(3200);

    size_t listed = 0;
    size_t scanned = 0;

    File entry = directory.openNextFile();

    while (
        entry &&
        listed < MAX_LISTED_SCRIPTS &&
        scanned < MAX_SCANNED_ENTRIES
    ) {
        ++scanned;

        if (!entry.isDirectory()) {
            String name = String(entry.name());

            int slash = name.lastIndexOf('/');

            if (slash >= 0) {
                name = name.substring(slash + 1);
            }

            size_t size = entry.size();

            if (
                validFilename(name) &&
                size > 0 &&
                size <= MAX_SCRIPT_BYTES
            ) {
                if (listed > 0) {
                    json += ",";
                }

                // Filename uses a restricted character set,
                // so it cannot inject JSON syntax.
                json += "{\"name\":\"";
                json += name;
                json += "\",\"size\":";
                json += String(
                    static_cast<unsigned long>(size)
                );
                json += "}";

                ++listed;
            }
        }

        entry.close();
        entry = directory.openNextFile();
    }

    // More entries exist if iteration stopped at a limit.
    bool truncated = static_cast<bool>(entry);

    if (entry) {
        entry.close();
    }

    directory.close();

    json += "],\"truncated\":";
    json += truncated ? "true" : "false";
    json += "}";

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
}

void sendScriptPreview() {
    if (
        safety::getState() != 
        safety::State::DISARMED
    ) {
        server.send(
            409,
            "text/plain",
            "Preview requires DISARMED state"
        );
        return;
    }

    if (!server.hasArg("name")) {
        server.send(
            400,
            "text/plain",
            "Missing filename"
        );
        return;
    }

    const String filename = server.arg("name");

    String content;
    String error;

    if (!sd_storage::loadScript(
        filename,
        content,
        error
    )) {
        server.send(
            404,
            "text/plain",
            "Preview unavailable: " + error
        );
        return;
    }

    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader(
        "X-Content-Type-Options",
        "nosniff"
    );

    server.send(
        200,
        "text/plain; charset=utf-8",
        content
    );
}

} // namespace

void begin() {
    Serial.println("[WEB] INITIALIZING");

    server.on("/", HTTP_GET, []() {
        server.sendHeader("Cache-Control", "no-store");

        server.send_P(
            200,
            "text/html; charset=utf-8",
            PAGE
        );
    });

    server.on(
        "/api/status",
        HTTP_GET,
        sendStatus
    );

    server.on(
        "/api/scripts",
        HTTP_GET,
        sendScripts
    );

    server.on(
        "/api/script",
        HTTP_GET,
        sendScriptPreview
    );

    server.onNotFound([]() {
        server.send(
            404,
            "text/plain",
            "Not Found"
        );
    });

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    WiFi.begin("Wokwi-GUEST", "", 6);

    Serial.println(
        "[WEB] CONNECTING TO WOKWI-GUEST"
    );
}

void update() {
    if (WiFi.status() != WL_CONNECTED) {
        if (serverStarted) {
            server.stop();
            serverStarted = false;

            Serial.println("[WEB] DISCONNECTED");
        }
        return;
    }

    if (!serverStarted) {
        server.begin();
        serverStarted = true;

        Serial.print("[WEB] IP: ");
        Serial.println(WiFi.localIP());

        Serial.println("[WEB] SERVER READY");
        Serial.println("[WEB] PORT: 80");
    }

    server.handleClient();
}

}
}

#else

namespace kusb {
namespace web_ui {

void begin() {
    Serial.println("[WEB] DISABLED");
}

void update() {}

}
}

#endif
