// Auto-generated from sdcard/www for the physical HW06 build.
#include <Arduino.h>
#include <cstring>
#include "web_assets.h"
#if defined(KUSB_ENABLE_REAL_WEB) && !defined(KUSB_WOKWI)
namespace kusb { namespace web_assets {
static const char index[] PROGMEM = R"KUSBWWW6684(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport"
        content="width=device-width, initial-scale=1">

  <title>kUSB // Device Monitor</title>

  <link rel="stylesheet" href="/style.css">
  <script src="/app.js" defer></script>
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
      <div class="section-title">SCRIPT PREVIEW</div>
      <div class="section-count">READ ONLY</div>
    </div>

    <div class="panel">
      <div id="preview-filename" class="label">
        NO FILE OPEN
      </div>

      <div
        id="script-preview"
        class="code-viewer"
        role="region"
        aria-label=""DuckScript source code"
      >
        select a file above to preview its content.
      </div>

      <div class="validation-panel">
        <div
          id="validation-state"
          class="validation-state pending"
          role="status"
          aria-live="polite"
        >
          NOT VALIDATED
        </div>


        <pre
          id="validation-detail"
          class="validation-detail"
        ></pre>
      </div>
    </div>

    <footer>
      CONFIGURATION MODE // NO AUTOMATIC USB INPUT<br>
      LOCAL PHYSICAL CONFIRMATION REQUIRED FOR EXECUTION<br>
      STATUS: 1.5S REFRESH // LIBRARY: 5S REFRESH
    </footer>
  </main>
</body>

<section class="kb-studio" id="kb-studio">
  <div class="kb-studio-heading">
    <div>
      <div class="kb-eyebrow">DEVELOPMENT / DUCKSCRIPT</div>
      <h2>Script Studio</h2>
      <p>Create, edit and validate kUSB scripts.</p>
    </div>
    <span class="kb-version">EDITOR 0.1</span>
  </div>

  <div class="kb-studio-toolbar">
    <label class="kb-file-label" for="kb-filename">
      Filename
    </label>
    <input
      id="kb-filename"
      value="new_script.duck"
      spellcheck="false"
      maxlength="40"
    />

    <button id="kb-new" type="button">New</button>
    <button id="kb-import" type="button">Import file</button>
    <button id="kb-load-sd" type="button">Load from SD</button>

    <input
      id="kb-file-picker"
      type="file"
      accept=".duck,.txt"
      hidden
    />
  </div>

  <div class="kb-studio-body">
    <div class="kb-editor-column">
      <div class="kb-editor-topbar">
        <span>DUCKSCRIPT EDITOR</span>
        <span id="kb-metrics">1 line / 0 bytes</span>
        <span id="kb-dirty-status">UNCHANGED</span>
      </div>

      <div class="kb-code-editor">
        <pre id="kb-lines" aria-hidden="true">1</pre>
        <textarea
          id="kb-code"
          spellcheck="false"
          wrap="off"
          aria-label="DuckScript source code"
          placeholder="REM My first script"
        ></textarea>
      </div>
    </div>

    <aside class="kb-builder">
      <div class="kb-builder-heading">DEVICE LIBRARY</div>

      <div class="kb-builder-heading">
        RECOVERY LIBRARY
      </div>

      <button id="kb-refresh-recovery" type="button">
        Refresh recovery
      </button>

      <div id="kb-recovery-library" class="kb-device-library">
        Loading recovery...
      </div>

      <div class="kb-builder-divier"></div>

      <button id="kb-refresh-library" type="button">
        Refresh scripts
      </button>

      <div id="kb-device-library" class="kb-device-library">
        Loading Scripts...
      </div>

      <div class="kb-builder-divider"></div>
      <div class="kb-builder-heading">COMMAND BUILDER</div>

      <label for="kb-command">Command</label>
      <select id="kb-command">
        <option value="STRING">STRING</option>
        <option value="STRINGLN">STRINGLN</option>
        <option value="DELAY">DELAY</option>
        <option value="WAIT">WAIT</option>
        <option value="DEFAULT_DELAY">DEFAULT_DELAY</option>
        <option value="ENTER">ENTER</option>
        <option value="KEY">KEY (e.g. F5 / TAB)</option>
        <option value="LAYOUT">LAYOUT (US / CH)</option>
        <option value="REM">REM</option>
      </select>

      <label for="kb-argument">Value</label>
      <input
        id="kb-argument"
        placeholder="Hello from kUSB"
      />

      <button id="kb-add-command" type="button">
        + Add command
      </button>

      <div class="kb-builder-divider"></div>

      <label for="kb-drafts">Saved browser drafts</label>
      <select id="kb-drafts">
        <option value="">Choose a draft</option>
      </select>

      <button id="kb-load-draft" type="button">
        Open draft
      </button>

      <p class="kb-builder-note">
        Browser drafts are not saved to the ESP32 device.
      </p>
    </aside>
  </div>

  <div class="kb-studio-actions">
    <button id="kb-validate" type="button">
      Validate script
    </button>
    <button id="kb-save-draft" type="button">
      Save browser draft
    </button>
    <button id="kb-download" type="button" class="kb-primary">
      Download .duck
    </button>
    <button id="kb-save-sd" type="button">
      Save to device
    </button>
    <button id="kb-select-device" type="button" class="kb-primary">
      Select for physical run
    </button>
    <button id="kb-update-sd" type="button">
      Save Changes
    </button>
    <button id="kb-rename-sd" type="button">
      Rename Script
    </button>
    <button id="kb-duplicate-sd", type="button">
      Duplicate Script
    </button>
    <button id="kb-delete-sd", type="button">
      Delete Script
    </button>
  </div>

  <div id="kb-message" class="kb-message" role="status">
    Editor ready.
  </div>
</section>

</html>
)KUSBWWW6684";
static const char css[] PROGMEM = R"KUSBWWW9649(
:root {
  color-scheme: dark;

  --bg: #191d20;
  --panel: #252b2e;
  --border: #3b4245;
  --text: #e1e4e2;
  --muted: #969e9d;
  --accent: #df9852;
}

* {
  box-sizing: border-box;
}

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

.logo span {
  color: var(--accent);
}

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
  color: var(--muted);
  font-size: 12px;
}

.script-list {
  border: 1px solid var(--border);
}

.script-row {
  appearance: none;
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 16px;

  width: 100%;
  padding: 17px 20px;

  background: var(--panel);
  color: var(--text);

  border: 0;
  border-left: 3px solid transparent;
  border-bottom: 1px solid var(--border);
  border-radius: 0;

  font: inherit;
  text-align: left;
  cursor: pointer;
}

.script-row:last-child {
  border-bottom: 0;
}

.script-row:hover {
  background: #30373a;
}

.script-row.selected {
  border-left-color: var(--accent);
  background: #2e302d;
}

.script-row:focus-visible {
  outline: 2px solid var(--accent);
  outline-offset: -2px;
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

footer {
  margin-top: 30px;
  color: var(--muted);
  font-size: 11px;
  line-height: 1.9;
}


/* STEP 9.6 - SCRIPT VALIDATION */

.validation-panel {
    margin-top: 16px;
    padding: 15px 16px;
    background: #1b2022;
    border: 1px solid var(--border);
}

.validation-state {
    font-size: 12px;
    font-weight: 700;
    letter-spacing: 0.7px;
}

.validation-state.valid {
    color: #8bc9a3;
}

.validation-state.invalid {
    color: #e58c79;
}

.validation-state.pending {
    color: var(--accent);
}

.validation-state.unavailable {
    color: var(--muted);
}

.validation-detail {
    margin: 9px 0 0;
    color: var(--muted);
    font-family: Consolas, monospace;
    font-size: 12px;
    line-height: 1.7;
    white-space: pre-wrap;
    overflow-wrap: anywhere;
}

.validation-detail:empty {
    display: none;
}


/* STEP 9.7 - DUCKSCRIPT CODE VIEWER */

.code-viewer {
    margin-top: 18px;
    padding: 10px 0;

    background: #1b2022;
    border: 1px solid var(--border);

    font-family: Consolas, monospace;
    font-size: 12px;
    line-height: 1.8;

    max-height: 440px;
    overflow: auto;
    tab-size: 4;
}

.code-line {
    display: grid;
    grid-template-columns: 48px minmax(0, 1fr);
    min-height: 22px;
}

.code-line-number {
    padding: 0 12px 0 6px;

    color: #707b80;
    text-align: right;
    user-select: none;

    border-right: 1px solid #343b3e;
}

.code-line-content {
    padding: 0 14px;

    color: var(--text);
    white-space: pre-wrap;
    overflow-wrap: anywhere;
    min-width: 0;
}

.token-comment {
    color: #8bc9a3;
}

.token-command {
    color: #df9852;
    font-weight: 600;
}

.token-unknown {
    color: #e58c79;
}

.code-line.is-error {
    background: #392728;
    box-shadow: inset 3px 0 0 #e58c79;
}

.code-line.is-error .code-line-number {
    color: #e58c79;
    font-weight: 700;
}

.code-line.is-error .code-line-content {
    color: #f2b1a2;
}



/* STEP 9.8 - SAFETY LOCK */

.script-row:disabled {
    opacity: 0.5;
    cursor: not-allowed;
}

.script-row:disabled:hover {
    background: var(--panel);
}



/* =========================================
   kUSB SCRIPT STUDIO
   ========================================= */

.kb-studio {
  max-width: 1160px;
  margin: 32px auto;
  padding: 24px;
  color: #d9dee2;
  background: #22282d;
  border: 1px solid #41494e;
  border-radius: 8px;
  font-family: inherit;
}

.kb-studio * {
  box-sizing: border-box;
}

.kb-studio-heading,
.kb-studio-toolbar,
.kb-editor-topbar,
.kb-studio-actions {
  display: flex;
  align-items: center;
  gap: 10px;
}

.kb-studio-heading {
  justify-content: space-between;
  margin-bottom: 24px;
}

.kb-studio h2 {
  margin: 4px 0;
  color: #f0f2f3;
  font-size: 24px;
  letter-spacing: -0.5px;
}

.kb-studio p {
  margin: 4px 0;
  color: #98a2a9;
  font-size: 13px;
}

.kb-eyebrow,
.kb-version,
.kb-editor-topbar,
.kb-builder-heading {
  font-size: 10px;
  font-weight: 700;
  letter-spacing: 1.3px;
  color: #db9a5a;
}

.kb-version {
  padding: 7px 10px;
  border: 1px solid #5c503f;
  white-space: nowrap;
}

.kb-studio-toolbar {
  flex-wrap: wrap;
  margin-bottom: 16px;
}

.kb-studio button,
.kb-studio input,
.kb-studio select {
  border: 1px solid #49535a;
  border-radius: 4px;
  background: #30383e;
  color: #e4e8eb;
  font: inherit;
  font-size: 12px;
}

.kb-studio button {
  padding: 10px 13px;
  cursor: pointer;
}

.kb-studio button:hover {
  border-color: #d89a5b;
}

.kb-studio button:focus-visible,
.kb-studio input:focus-visible,
.kb-studio select:focus-visible,
.kb-code-editor textarea:focus-visible {
  outline: 2px solid #d89a5b;
  outline-offset: 1px;
}

.kb-studio input,
.kb-studio select {
  padding: 10px;
  min-width: 0;
}

.kb-file-label {
  font-size: 11px;
  color: #9eaab2;
}

#kb-filename {
  width: 190px;
  font-family: monospace;
}

.kb-studio-body {
  display: grid;
  grid-template-columns: minmax(0, 1fr) 230px;
  gap: 14px;
}

.kb-editor-column {
  min-width: 0;
  border: 1px solid #485159;
}

.kb-editor-topbar {
  justify-content: space-between;
  background: #30383e;
  padding: 12px;
}

#kb-metrics {
  color: #9ca7ae;
  font-weight: 400;
  letter-spacing: 0;
}

.kb-code-editor {
  display: flex;
  height: 380px;
  background: #191e22;
  overflow: hidden;
}

#kb-lines {
  flex: 0 0 48px;
  margin: 0;
  padding: 14px 10px;
  overflow: hidden;
  text-align: right;
  color: #67747d;
  user-select: none;
  border-right: 1px solid #354047;
  font: 13px/22px Consolas, monospace;
}

#kb-code {
  flex: 1;
  min-width: 0;
  height: 100%;
  padding: 14px;
  margin: 0;
  resize: none;
  overflow: auto;
  background: transparent;
  border: 0;
  border-radius: 0;
  color: #e3e8ec;
  white-space: pre;
  tab-size: 4;
  font: 13px/22px Consolas, monospace;
}

.kb-builder {
  display: flex;
  flex-direction: column;
  gap: 10px;
  padding: 16px;
  background: #2b3237;
  border: 1px solid #485159;
}

.kb-builder-heading {
  margin-bottom: 6px;
}

.kb-builder label {
  font-size: 11px;
  color: #a8b2b8;
}

.kb-builder button {
  width: 100%;
}

.kb-builder-divider {
  border-top: 1px solid #465057;
  margin: 12px 0;
}

.kb-builder .kb-builder-note {
  font-size: 11px;
  line-height: 1.5;
}

.kb-studio-actions {
  justify-content: flex-end;
  flex-wrap: wrap;
  margin-top: 16px;
}

.kb-studio button.kb-primary {
  background: #bd8045;
  border-color: #bd8045;
  color: #181d20;
  font-weight: 700;
}

.kb-studio button.kb-primary:hover {
  background: #dfa467;
}

.kb-message {
  margin-top: 16px;
  padding: 12px;
  background: #30383e;
  border-left: 3px solid #7d8992;
  font: 12px/1.6 Consolas, monospace;
  white-space: pre-wrap;
}

.kb-message[data-kind="success"] {
  border-left-color: #70b68a;
}

.kb-message[data-kind="error"] {
  border-left-color: #d46c64;
}

@media (max-width: 800px) {
  .kb-studio {
    margin: 16px;
    padding: 15px;
  }

  .kb-studio-body {
    grid-template-columns: 1fr;
  }

  .kb-studio-actions {
    justify-content: stretch;
  }

  .kb-studio-actions button {
    flex: 1;
  }
}
/* Script Studio device library */

.kb-device-library {
  display: flex;
  flex-direction: column;
  gap: 5px;
  max-height: 220px;
  overflow-y: auto;
}

.kb-device-library button {
  width: 100%;
  text-align: left;
  font-family: Consolas, monospace;
  font-size: 12px;
  padding: 10px;
  background: #22282d;
}

.kb-device-library button:hover {
  background: #393e41;
  border-color: #d89a5b;
}

.kb-device-library .kb-library-empty {
  color: #98a2a9;
  font-size: 12px;
}
#kb-dirty-status {
  color: #8a969e;
  font-size: 10px;
  letter-spacing: 0.6px;
}

#kb-dirty-status[data-dirty="true"] {
  color: #e0a15e;
  font-weight: 700;
}

#kb-update-sd {
  border-color: #b9844e;
  color: #e5ae77;
}

#kb-update-sd:hover {
  background: #423629;
}
/* Recoverable delete action */

#kb-delete-sd {
  color: #e18c83;
  border-color: #75413d;
}

#kb-delete-sd:hover {
  background: #462a29;
  border-color: #d37369;
}
@media (max-width: 560px) {
  .grid {
    grid-template-columns: 1fr;
  }

  main {
    margin-top: 25px;
  }
}
)KUSBWWW9649";
static const char js[] PROGMEM = R"KUSBWWW48014(
"use strict";

let currentSelected = "";
let previewRequestId = 0;
let previewLocked = false;

function highlightSelected() {
  document.querySelectorAll(".script-row").forEach(row => {
    row.classList.toggle(
      "selected",
      row.dataset.name === currentSelected
    );
  });
}

async function refreshStatus() {
  try {
    const response = await fetch("/api/status", {
      cache: "no-store"
    });

    if (!response.ok) {
      throw new Error("Status unavailable");
    }

    const data = await response.json();

    document.getElementById("connection").textContent =
      "CONNECTED";

    document.getElementById("state").textContent =
      data.state;

    document.getElementById("executor").textContent =
      data.executing ? "RUNNING" : "IDLE";

    document.getElementById("sd").textContent =
      data.sdReady ? (data.storage || "READY") : "UNAVAILABLE";

    currentSelected = data.selected || "";

    document.getElementById("selected").textContent =
      currentSelected || "NONE";

    highlightSelected();
    
    const locked = data.state !== "DISARMED";

    if (locked && !previewLocked) {
        // Invalidate any unfinished preview requests.
        ++previewRequestId;

        document.getElementById(
            "preview-filename"
        ).textContent = "PREVIEW LOCKED";

        document.getElementById(
            "script-preview"
        ).textContent = 
            "Preview unavailable while device is " +
            data.state;
        
        showValidation(
            "unavailable",
            "PREVIEW LOCKED",
            "Use STOP to return to DISARMED"
        );
    }

    previewLocked = locked;

    document.querySelectorAll(".script-row").forEach(row => {
        row.disabled = locked;
    });

  } catch (error) {
    document.getElementById("connection").textContent =
      "DISCONNECTED";
  }
}

async function refreshScripts() {
  const list = document.getElementById("script-list");
  const count = document.getElementById("script-count");

  try {
    const response = await fetch("/api/scripts", {
      cache: "no-store"
    });

    if (!response.ok) {
      throw new Error("Library unavailable");
    }

    const data = await response.json();

    if (!Array.isArray(data.scripts)) {
      throw new Error("Invalid response");
    }

    list.replaceChildren();

    count.textContent =
      data.scripts.length +
      (data.truncated ? "+ SCRIPTS" : " SCRIPTS");

    if (data.scripts.length === 0) {
      const empty = document.createElement("div");
      empty.className = "empty";
      empty.textContent = "No scripts found";
      list.appendChild(empty);
      return;
    }

    for (const script of data.scripts) {
      const row = document.createElement("button");
      row.type = "button";
      row.disabled = previewLocked;
      row.className = "script-row";
      row.dataset.name = script.name;

      const name = document.createElement("span");
      name.className = "script-name";
      name.textContent = script.name;

      const size = document.createElement("span");
      size.className = "script-size";
      size.textContent = script.size + " B";

      row.appendChild(name);
      row.appendChild(size);

      row.addEventListener("click", () => {
        previewScript(script.name);
      });

      list.appendChild(row);
    }

    highlightSelected();

  } catch (error) {
    count.textContent = "ERROR";
    list.replaceChildren();

    const message = document.createElement("div");
    message.className = "empty";
    message.textContent = "Unable to read script library";

    list.appendChild(message);
  }
}

function renderScriptPreview(content, errorLine = 0) {
    const viewer = 
      document.getElementById("script-preview");

    
      // Normalize windows and unix line endings.
      let normalized = content.replace(/\r\n?/g, "\n");

      // ignore the single final newline, matching
      // the firmware's script line counting
      if (normalized.endsWith("\n")) {
        normalized = normalized.slice(0, -1);
      }

      const lines = normalized.split("\n");
      const fragment = document.createDocumentFragment();

      const knownCommands = new Set([
        "STRING",
        "STRINGLN",
        "DELAY",
        "WAIT",
        "DEFAULT_DELAY",
        "DEFAULTDELAY",
        "ENTER",
        "LAYOUT", "KEYBOARD_LAYOUT", "KEY",
        "TAB", "ESCAPE", "BACKSPACE", "DELETE", "SPACE",
        "HOME", "END", "INSERT", "PAGEUP", "PAGEDOWN",
        "UP", "DOWN", "LEFT", "RIGHT", "CTRL", "SHIFT",
        "ALT", "GUI", "WIN", "ALTGR"
      ]);

      lines.forEach((line, index) => {
        const lineNumber = index + 1;

        const row = document.createElement("div");
        row.className = "code-line";

        if (lineNumber === errorLine) {
            row.classList.add("is-error");
        }

        const number = document.createElement("span");
        number.className = "code-line-number";
        number.textContent = String(lineNumber);

        const code = document.createElement("span");
        code.className = "code-line-content";

        const trimmed = line.trimStart();

        // Comments: render the entire line in green
        if (
            /^REM(?:\s|$)/i.test(trimmed) ||
            trimmed.startsWith("//")
        ) {
            const comment = document.createElement("span");
            comment.className = "token-comment";
            comment.textContent = line;

            code.appendChild(comment);
        } else {
            // Separate the command keyword from its arguments
            const match = line.match(
                /^(\s*)([A-Za-z0-9_+]+)(?=\s|$)/
            );

            if (match) {
                const leadingWhitespace = match[1];
                const keyword = match[2];
                const upperKeyword = keyword.toUpperCase();

                code.appendChild(
                    document.createTextNode(leadingWhitespace)
                );

                const token = document.createElement("span");

                token.className = knownCommands.has(upperKeyword)
                    ? "token-command"
                    : "token-unknown";
                
                token.textContent = keyword;
                code.appendChild(token);

                const remainder = line.slice(match[0].length);

                code.appendChild(
                    document.createTextNode(remainder)
                );
            } else {
                code.textContent = line;
            }
            
        }

        row.appendChild(number);
        row.appendChild(code);
        fragment.appendChild(row);
      });

      // Safe: never interpret DuckScript as HTML
      viewer.replaceChildren(fragment);
}

function showValidation(state, title, detail = "") {
    const stateElement =
        document.getElementById("validation-state");

    const detailElement =
        document.getElementById("validation-detail");

    stateElement.className =
        "validation-state " + state;

    stateElement.textContent = title;
    detailElement.textContent = detail;
}

async function previewScript(filename) {

    if (previewLocked) {
        return;
    }
    const requestId = ++previewRequestId;

    const filenameElement =
        document.getElementById("preview-filename");

    const previewElement =
        document.getElementById("script-preview");

    filenameElement.textContent = filename;
    previewElement.textContent = "Loading script...";

    showValidation(
        "pending",
        "VALIDATING...",
        "Reading script from microSD"
    );

    const encodedName = encodeURIComponent(filename);

    // STEP 1: Load the script contents.
    let content;

    try {
        const response = await fetch(
            "/api/script?name=" + encodedName,
            { cache: "no-store" }
        );

        content = await response.text();

        if (requestId !== previewRequestId) {
            return;
        }

        if (!response.ok) {
            throw new Error(content);
        }

        renderScriptPreview(content);

    } catch (error) {
        if (requestId !== previewRequestId) {
            return;
        }

        previewElement.textContent =
            "Preview unavailable";

        showValidation(
            "unavailable",
            "PREVIEW DENIED",
            error.message
        );

        return;
    }

    // STEP 2: Validate the script.
    try {
        const response = await fetch(
            "/api/validate?name=" + encodedName,
            { cache: "no-store" }
        );

        if (requestId !== previewRequestId) {
            return;
        }

        if (!response.ok) {
            if (response.status === 409) {
                showValidation(
                    "unavailable",
                    "VALIDATION UNAVAILABLE",
                    "Device must be DISARMED"
                );
                return;
            }

            throw new Error(
                "Validation API returned HTTP " +
                response.status
            );
        }

        const result = await response.json();

        if (requestId !== previewRequestId) {
            return;
        }

        if (typeof result.valid !== "boolean") {
            throw new Error("Invalid API response");
        }

        // VALID SCRIPT
        if (result.valid) {
            showValidation(
                "valid",
                "VALID SCRIPT",
                result.lines +
                " lines checked | 0 errors"
            );

            return;
        }

        // INVALID SCRIPT
        const lineNumber = Number(result.errorLine);

        let detail =
            result.error || "Unknown validation error";

        if (
            Number.isInteger(lineNumber) &&
            lineNumber > 0
        ) {
            const lines = content.split(/\r?\n/);
            const problemLine = lines[lineNumber - 1];

            detail =
                "Line " + lineNumber + ": " + detail;

            if (problemLine !== undefined) {
                detail += "\n> " + problemLine;
            }
        }

        renderScriptPreview(content, lineNumber);

        showValidation(
            "invalid",
            "INVALID SCRIPT",
            detail
        );

    } catch (error) {
        if (requestId !== previewRequestId) {
            return;
        }

        showValidation(
            "unavailable",
            "VALIDATION ERROR",
            error.message
        );
    }
}

refreshStatus();
refreshScripts();

setInterval(refreshStatus, 1500);
setInterval(refreshScripts, 5000);



/* =========================================
   kUSB SCRIPT STUDIO v0.1
   Browser-only editing and draft storage.
   No remote script execution or SD writes.
   ========================================= */

(() => {
  "use strict";

  const DRAFT_PREFIX = "kusb.script-studio.";
  const MAX_BYTES = 4096;
  const MAX_LINES = 64;
  const MAX_LINE_BYTES = 160;

  const encoder = new TextEncoder();

  function initializeStudio() {
    const root = document.getElementById("kb-studio");
    if (!root) return;

    const el = id => document.getElementById(id);

    const code = el("kb-code");
    const lines = el("kb-lines");
    const filename = el("kb-filename");
    const metrics = el("kb-metrics");
    const message = el("kb-message");
    const picker = el("kb-file-picker");
    const command = el("kb-command");
    const argument = el("kb-argument");
    const drafts = el("kb-drafts");
    let baseline = {
        name: "",
        source: "local",
        original: "",
        displayed: ""
    };

    function markClean(source = "local", raw = code.value) {
        baseline = {
            name: filename.value.trim(),
            source,
            original: raw,
            displayed: code.value
        };

        refreshEditor();
    }

    function hasUnsavedChanges() {
        return (
            filename.value.trim() !== baseline.name ||
            code.value !== baseline.displayed
        );
    }

    window.kusbStudio = {
        getBaseline: () => ({ ...baseline }),
        hasUnsavedChanges,

        markSavedToSd: () => {
            markClean("sd", code.value);
        }
    };

    const byteLength = value =>
      encoder.encode(value).length;

    function safeFilename(value) {
      return (
        value.length <= 40 &&
        /^[A-Za-z0-9_-][A-Za-z0-9_.-]*\.(duck|txt)$/i
          .test(value) &&
        !value.includes("..")
      );
    }

    function report(text, success = true) {
      message.textContent = text;
      message.dataset.kind = success
        ? "success"
        : "error";
    }

    function refreshEditor() {
      const value = code.value;
      const count = value.split("\n").length;
      const bytes = byteLength(value);
      
      lines.textContent =
        Array.from(
          { length: count },
          (_, i) => i + 1
        ).join("\n");

      metrics.textContent =
        `${count}/${MAX_LINES} lines / ` +
        `${bytes}/${MAX_BYTES} bytes`;
    
      const dirtyStatus =
        document.getElementById("kb-dirty-status");

        if (dirtyStatus) {
            dirtyStatus.textContent = hasUnsavedChanges()
              ? "UNSAVED CHANGES"
              : "UNCHANGED";
            
            dirtyStatus.dataset.dirty =
              hasUnsavedChanges() ? "true" : "false";
        }
    }

    function setScript(name, text, source = "local") {
      if (!safeFilename(name)) {
        report("Invalid script filename.", false);
        return false;
      }

      if (byteLength(text) > MAX_BYTES) {
        report("Script exceeds 4096 bytes.", false);
        return false;
      }

      filename.value = name;
      code.value = text.replace(/\r\n/g, "\n");

      markClean(source, text);

      refreshEditor();
      report(`Loaded ${name}`);

      return true;
    }

    function validateScript() {
      const text = code.value.replace(/\r\n/g, "\n");
      const sourceLines = text.split("\n");

      if (!safeFilename(filename.value.trim())) {
        return {
          valid: false,
          detail: "Invalid filename. Use a safe .duck or .txt name."
        };
      }

      if (byteLength(text) > MAX_BYTES) {
        return {
          valid: false,
          detail: `Script exceeds ${MAX_BYTES} bytes.`
        };
      }

      // Ignore one final empty entry caused by
      // a trailing newline.
      const checkedLines = [...sourceLines];

      if (
        checkedLines.length > 1 &&
        checkedLines[checkedLines.length - 1] === ""
      ) {
        checkedLines.pop();
      }

      if (checkedLines.length > MAX_LINES) {
        return {
          valid: false,
          detail: `Script exceeds ${MAX_LINES} lines.`
        };
      }

      for (let i = 0; i < checkedLines.length; i++) {
        const raw = checkedLines[i];
        const line = raw.trim();
        const lineNumber = i + 1;

        if (byteLength(raw) > MAX_LINE_BYTES) {
          return {
            valid: false,
            detail: `Line ${lineNumber}: Line too long.`
          };
        }

        if (!line) continue;

        if (
          /^REM(?:\s|$)/i.test(line) ||
          line.startsWith("//")
        ) {
          continue;
        }

        const parsed = line.match(
          /^([A-Za-z0-9_+]+)(?:\s+(.*))?$/
        );

        if (!parsed) {
          return {
            valid: false,
            detail: `Line ${lineNumber}: Invalid command syntax.`
          };
        }

        const keyword = parsed[1].toUpperCase();
        const value = parsed[2];

        if (
          keyword === "STRING" ||
          keyword === "STRINGLN"
        ) {
          if (value === undefined || value.length === 0) {
            return {
              valid: false,
              detail: `Line ${lineNumber}: Missing text.`
            };
          }
          continue;
        }

        if (keyword === "ENTER") {
          if (value !== undefined && value.trim()) {
            return {
              valid: false,
              detail: `Line ${lineNumber}: ENTER takes no argument.`
            };
          }
          continue;
        }

        if ([
          "DELAY",
          "WAIT",
          "DEFAULT_DELAY",
          "DEFAULTDELAY"
        ].includes(keyword)) {
          if (
            value === undefined ||
            !/^\d+$/.test(value.trim()) ||
            Number(value) > 60000
          ) {
            return {
              valid: false,
              detail:
                `Line ${lineNumber}: Invalid delay (0-60000 ms).`
            };
          }
          continue;
        }

        if (keyword === "LAYOUT" || keyword === "KEYBOARD_LAYOUT") {
          if (/^(US|EN_US|CH|DE_CH|SWISS)$/i.test((value || "").trim())) {
            continue;
          }
          return {
            valid: false,
            detail: `Line ${lineNumber}: Layout must be US or CH.`
          };
        }

        // Mirrors the firmware's named-key / modifier grammar. This is
        // a local quick check only; device preflight remains authoritative.
        const shortcut = keyword === "KEY" ? (value || "") : line;
        const tokens = shortcut.replace(/\+/g, " ").trim()
          .toUpperCase().split(/\s+/).filter(Boolean);
        const modifiers = new Set([
          "CTRL", "CONTROL", "SHIFT", "ALT", "GUI", "WIN", "WINDOWS",
          "ALTGR", "RALT"
        ]);
        const namedKeys = new Set([
          "ENTER", "RETURN", "ESC", "ESCAPE", "BACKSPACE", "BKSP",
          "TAB", "SPACE", "CAPSLOCK", "PRINTSCREEN", "SCROLLLOCK",
          "PAUSE", "INSERT", "HOME", "PAGEUP", "DELETE", "DEL",
          "END", "PAGEDOWN", "RIGHT", "RIGHTARROW", "LEFT", "LEFTARROW",
          "DOWN", "DOWNARROW", "UP", "UPARROW", "NUMLOCK"
        ]);
        const validNamedKey = key =>
          /^[A-Z0-9]$/.test(key) || /^F(?:[1-9]|1[0-2])$/.test(key) ||
          namedKeys.has(key);
        const seenMods = new Set();
        let hasKey = false;
        let validShortcut = tokens.length > 0 && tokens.length <= 5;
        for (const token of tokens) {
          if (!validShortcut) break;
          if (modifiers.has(token) && !hasKey) {
            // Keep aliases but reject a repeated exact modifier.
            if (seenMods.has(token)) validShortcut = false;
            seenMods.add(token);
          } else if (!hasKey && validNamedKey(token)) {
            hasKey = true;
          } else {
            validShortcut = false;
          }
        }
        if (validShortcut && hasKey) continue;

        return {
          valid: false,
          detail:
            `Line ${lineNumber}: Unsupported command: ${keyword}`
        };
      }

      return {
        valid: true,
        detail:
          `Quick check passed: ${checkedLines.length} lines, ` +
          `${byteLength(text)} bytes. ` +
          `Device preflight is still required.`
      };
    }

    function refreshDrafts() {
      drafts.replaceChildren();

      const placeholder =
        new Option("Choose a draft", "");

      drafts.add(placeholder);

      try {
        const names = [];

        for (let i = 0; i < localStorage.length; i++) {
          const key = localStorage.key(i);

          if (key && key.startsWith(DRAFT_PREFIX)) {
            names.push(key.slice(DRAFT_PREFIX.length));
          }
        }

        names.sort();

        for (const name of names) {
          drafts.add(new Option(name, name));
        }
      } catch {
        report("Browser storage is unavailable.", false);
      }
    }

    code.addEventListener("input", refreshEditor);

    filename.addEventListener("input", refreshEditor);

    code.addEventListener("scroll", () => {
      lines.scrollTop = code.scrollTop;
    });

    el("kb-new").addEventListener("click", () => {
      // Warn before discarding unsaved changes
      if (
        hasUnsavedChanges() &&
        !confirm("Discard unsaved editor changes?")
      ) {
        return;
      }
      //Create a new blank script
      filename.value = "new_script.duck";
      code.value = "REM New kUSB script\n";
      // Mark this new document as unchanged
      markClean("local")
      refreshEditor();
      report("New script created.");
      code.focus();
    });

    el("kb-import").addEventListener("click", () => {
      picker.click();
    });

    picker.addEventListener("change", async () => {
      const file = picker.files[0];
      if (!file) return;

      try {
        const text = await file.text();
        setScript(file.name, text);
      } catch (error) {
        report(`Import failed: ${error.message}`, false);
      }

      picker.value = "";
    });

    el("kb-load-sd").addEventListener(
      "click",
      async () => {
        const name = filename.value.trim();

        if (!safeFilename(name)) {
          report("Enter a valid SD script filename.", false);
          return;
        }

        try {
          const response = await fetch(
            `/api/script?name=${encodeURIComponent(name)}`,
            { cache: "no-store" }
          );

          if (!response.ok) {
            throw new Error(
              `Device returned HTTP ${response.status}`
            );
          }

          let text = await response.text();

          const contentType =
            response.headers.get("content-type") || "";

          if (contentType.includes("application/json")) {
            const result = JSON.parse(text);

            if (typeof result === "string") {
              text = result;
            } else {
              text =
                result.content ??
                result.script ??
                result.source ??
                result.text;
            }

            if (typeof text !== "string") {
              throw new Error(
                "Unknown script response format"
              );
            }
          }

          setScript(name, text, "sd");
        } catch (error) {
          report(`SD load failed: ${error.message}`, false);
        }
      }
    );

    el("kb-add-command").addEventListener(
      "click",
      () => {
        const keyword = command.value;
        const value = argument.value;

        let line = keyword;

        if (keyword !== "ENTER") {
          if (!value.length) {
            report("Enter a command value.", false);
            return;
          }

          line += ` ${value}`;
        }

        const separator =
          code.value.length &&
          !code.value.endsWith("\n")
            ? "\n"
            : "";

        code.value += separator + line + "\n";

        argument.value = "";
        refreshEditor();
        report(`Added ${keyword}`);
        code.focus();
      }
    );

    el("kb-validate").addEventListener(
      "click",
      () => {
        const result = validateScript();
        report(result.detail, result.valid);
      }
    );

    el("kb-save-draft").addEventListener(
      "click",
      () => {
        const name = filename.value.trim();

        if (!safeFilename(name)) {
          report("Invalid filename.", false);
          return;
        }

        try {
          localStorage.setItem(
            DRAFT_PREFIX + name,
            code.value
          );

          refreshDrafts();
          report(`Browser draft saved: ${name}`);
        } catch {
          report("Could not save browser draft.", false);
        }
      }
    );

    el("kb-load-draft").addEventListener(
      "click",
      () => {
        const name = drafts.value;
        if (!name) return;

        try {
          const text = localStorage.getItem(
            DRAFT_PREFIX + name
          );

          if (text === null) {
            report("Draft not found.", false);
            return;
          }

          setScript(name, text);
        } catch {
          report("Could not open browser draft.", false);
        }
      }
    );

    el("kb-download").addEventListener(
      "click",
      () => {
        const name = filename.value.trim();

        if (!safeFilename(name)) {
          report("Invalid filename.", false);
          return;
        }

        if (byteLength(code.value) > MAX_BYTES) {
          report("Script exceeds 4096 bytes.", false);
          return;
        }

        const blob = new Blob(
          [code.value],
          { type: "text/plain;charset=utf-8" }
        );

        const url = URL.createObjectURL(blob);
        const link = document.createElement("a");

        link.href = url;
        link.download = name;

        document.body.appendChild(link);
        link.click();
        link.remove();

        setTimeout(() => {
          URL.revokeObjectURL(url);
        }, 1000);

        report(`Downloaded ${name}`);
      }
    );

    setScript(
      "new_script.duck",
      "REM kUSB demonstration\n" +
      "DEFAULT_DELAY 100\n" +
      "STRING Hello from kUSB\n" +
      "DELAY 500\n" +
      "STRINGLN Script complete\n"
    );

    refreshDrafts();
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeStudio
    );
  } else {
    initializeStudio();
  }

  window.addEventListener("beforeunload", event => {
    if (!hasUnsavedChanges()) return;

    event.preventDefault();
    event.returnValue = "";
  });
})();

/* kUSB Script Studio – SD saving v0.2 */

(() => {
  function initializeSdSaving() {
    const button = document.getElementById("kb-save-sd");
    const filename = document.getElementById("kb-filename");
    const editor = document.getElementById("kb-code");
    const message = document.getElementById("kb-message");

    if (!button || !filename || !editor || !message) {
      return;
    }

    button.addEventListener("click", async () => {
      const name = filename.value.trim();
      const content = editor.value;
      const bytes = new TextEncoder().encode(content).length;

      if (
        !/^[A-Za-z0-9_-][A-Za-z0-9_.-]*\.(duck|txt)$/.test(name) ||
        name.length > 40 ||
        name.includes("..")
      ) {
        message.textContent = "Invalid script filename.";
        message.dataset.kind = "error";
        return;
      }

      if (!content || bytes > 4096) {
        message.textContent =
          "Script must contain 1–4096 bytes.";
        message.dataset.kind = "error";
        return;
      }

      button.disabled = true;
      message.textContent = "Validating and saving...";

      try {
        const response = await fetch(
          `/api/script/save?name=${encodeURIComponent(name)}`,
          {
            method: "POST",
            headers: {
              "Content-Type": "text/plain; charset=utf-8"
            },
            body: content
          }
        );

        const result = await response.text();

        message.textContent = result;
        message.dataset.kind = response.ok
          ? "success"
          : "error";
        
        if (response.ok) {
            window.kusbStudio?.markSavedToSd();

            document
              .getElementById("kb-refresh-library")
              ?.click();
        }
      } catch (error) {
        message.textContent =
          `Save failed: ${error.message}`;
        message.dataset.kind = "error";
      } finally {
        button.disabled = false;
      }
    });
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeSdSaving
    );
  } else {
    initializeSdSaving();
  }
})();


/* kUSB Script Studio - Device Library v0.3 */

(() => {
  function initializeDeviceLibrary() {
    const container =
      document.getElementById("kb-device-library");

    const refreshButton =
      document.getElementById("kb-refresh-library");

    const filename =
      document.getElementById("kb-filename");

    const loadButton =
      document.getElementById("kb-load-sd");

    if (
      !container ||
      !refreshButton ||
      !filename ||
      !loadButton
    ) {
      return;
    }

    async function refreshLibrary() {
      refreshButton.disabled = true;
      container.textContent = "Loading scripts...";

      try {
        const response = await fetch("/api/scripts", {
          cache: "no-store"
        });

        if (!response.ok) {
          throw new Error(`HTTP ${response.status}`);
        }

        const data = await response.json();

        if (!Array.isArray(data.scripts)) {
          throw new Error("Invalid library response");
        }

        container.replaceChildren();

        if (data.scripts.length === 0) {
          const empty = document.createElement("div");
          empty.className = "kb-library-empty";
          empty.textContent = "No scripts found";
          container.appendChild(empty);
          return;
        }

        for (const script of data.scripts) {
          const button = document.createElement("button");

          button.type = "button";
          button.textContent =
            `${script.name} (${script.size} B)`;

          button.addEventListener("click", () => {
            const confirmed = confirm(
              `Load ${script.name}? ` +
              "Unsaved editor changes will be replaced."
            );

            if (!confirmed) return;

            filename.value = script.name;
            loadButton.click();
          });

          container.appendChild(button);
        }

        if (data.truncated) {
          const notice = document.createElement("div");
          notice.className = "kb-library-empty";
          notice.textContent =
            "Only part of the library is displayed.";
          container.appendChild(notice);
        }

      } catch (error) {
        container.textContent =
          `Library unavailable: ${error.message}`;
      } finally {
        refreshButton.disabled = false;
      }
    }

    refreshButton.addEventListener(
      "click",
      refreshLibrary
    );

    refreshLibrary();
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeDeviceLibrary
    );
  } else {
    initializeDeviceLibrary();
  }
})();


/* =========================================
   kUSB SCRIPT STUDIO - EXISTING FILE UPDATE
   ========================================= */

(() => {
  "use strict";

  const encoder = new TextEncoder();

  function fingerprint(text) {
    let hash = 0x811c9dc5;

    for (const byte of encoder.encode(text)) {
      hash ^= byte;
      hash = Math.imul(hash, 0x01000193) >>> 0;
    }

    return hash.toString(16).padStart(8, "0");
  }

  function initializeUpdater() {
    const button =
      document.getElementById("kb-update-sd");

    const filename =
      document.getElementById("kb-filename");

    const code =
      document.getElementById("kb-code");

    const message =
      document.getElementById("kb-message");

    if (!button || !filename || !code || !message) {
      return;
    }

    function report(text, ok) {
      message.textContent = text;
      message.dataset.kind = ok ? "success" : "error";
    }

    button.addEventListener("click", async () => {
      const studio = window.kusbStudio;

      if (!studio) {
        report("Editor state unavailable.", false);
        return;
      }

      const original = studio.getBaseline();
      const currentName = filename.value.trim();

      // Only update a script actually loaded from SD.
      if (
        original.source !== "sd" ||
        original.name !== currentName
      ) {
        report(
          "Open the existing script from Device Library first.",
          false
        );
        return;
      }

      if (!studio.hasUnsavedChanges()) {
        report("No changes to save.", true);
        return;
      }

      if (
        !confirm(
          `Save changes to ${currentName} on microSD?`
        )
      ) {
        return;
      }

      button.disabled = true;
      report("Saving updated script...", true);

      try {
        const version = fingerprint(original.original);

        const url =
          "/api/script/update" +
          "?name=" + encodeURIComponent(currentName) +
          "&expected=" + encodeURIComponent(version);

        const response = await fetch(url, {
          method: "POST",
          headers: {
            "Content-Type": "text/plain; charset=utf-8"
          },
          body: code.value
        });

        const result = await response.text();

        report(result, response.ok);

        if (response.ok) {
          studio.markSavedToSd();

          document
            .getElementById("kb-refresh-library")
            ?.click();
        }
      } catch (error) {
        report("Save failed: " + error.message, false);
      } finally {
        button.disabled = false;
      }
    });
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeUpdater
    );
  } else {
    initializeUpdater();
  }
})();


/* =========================================
   kUSB SCRIPT STUDIO - RENAME v0.4
   ========================================= */

(() => {
  "use strict";

  const encoder = new TextEncoder();

  function fingerprint(text) {
    let hash = 0x811c9dc5;

    for (const byte of encoder.encode(text)) {
      hash ^= byte;
      hash = Math.imul(hash, 0x01000193) >>> 0;
    }

    return hash.toString(16).padStart(8, "0");
  }

  function initializeRename() {
    const button =
      document.getElementById("kb-rename-sd");

    const filename =
      document.getElementById("kb-filename");

    const message =
      document.getElementById("kb-message");

    if (!button || !filename || !message) {
      return;
    }

    function report(text, success) {
      message.textContent = text;
      message.dataset.kind = success
        ? "success"
        : "error";
    }

    button.addEventListener("click", async () => {
      const studio = window.kusbStudio;

      if (!studio) {
        report("Studio unavailable.", false);
        return;
      }

      const baseline = studio.getBaseline();

      // Only rename a script opened from microSD.
      if (
        baseline.source !== "sd" ||
        baseline.name !== filename.value.trim()
      ) {
        report(
          "Open a script from Device Library first.",
          false
        );
        return;
      }

      if (studio.hasUnsavedChanges()) {
        report(
          "Save or discard your unsaved changes first.",
          false
        );
        return;
      }

      const entered = prompt(
        "Enter the new script filename:",
        baseline.name
      );

      if (entered === null) {
        return;
      }

      const newName = entered.trim();

      const valid =
        newName.length <= 40 &&
        /^[A-Za-z0-9_-][A-Za-z0-9_.-]*\.(duck|txt)$/.test(newName) &&
        !newName.includes("..");

      if (!valid) {
        report(
          "Invalid filename. Use a safe .duck or .txt name.",
          false
        );
        return;
      }

      if (newName === baseline.name) {
        report("Filename has not changed.", false);
        return;
      }

      if (!confirm(
        `Rename ${baseline.name} to ${newName}?`
      )) {
        return;
      }

      button.disabled = true;
      report("Renaming script...", true);

      try {
        const version =
          fingerprint(baseline.original);

        const params = new URLSearchParams({
          old: baseline.name,
          new: newName,
          expected: version
        });

        const response = await fetch(
          `/api/script/rename?${params}`,
          {
            method: "POST"
          }
        );

        const result = await response.text();

        report(result, response.ok);

        if (response.ok) {
          // Open the renamed script to refresh
          // the editor's original-file baseline.
          filename.value = newName;

          document
            .getElementById("kb-load-sd")
            ?.click();

          document
            .getElementById("kb-refresh-library")
            ?.click();
        }

      } catch (error) {
        report(
          "Rename failed: " + error.message,
          false
        );
      } finally {
        button.disabled = false;
      }
    });
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeRename
    );
  } else {
    initializeRename();
  }
})();


/* =========================================
   kUSB SCRIPT STUDIO - DUPLICATE v0.5
   ========================================= */

(() => {
  "use strict";

  function fingerprint(text) {
    let hash = 0x811c9dc5;

    for (const byte of new TextEncoder().encode(text)) {
      hash ^= byte;
      hash = Math.imul(hash, 0x01000193) >>> 0;
    }

    return hash.toString(16).padStart(8, "0");
  }

  function initializeDuplicate() {
    const button =
      document.getElementById("kb-duplicate-sd");

    const filename =
      document.getElementById("kb-filename");

    const message =
      document.getElementById("kb-message");

    if (!button || !filename || !message) return;

    function report(text, success) {
      message.textContent = text;
      message.dataset.kind = success
        ? "success"
        : "error";
    }

    button.addEventListener("click", async () => {
      const studio = window.kusbStudio;

      if (!studio) {
        report("Studio unavailable.", false);
        return;
      }

      const original = studio.getBaseline();

      if (
        original.source !== "sd" ||
        original.name !== filename.value.trim()
      ) {
        report(
          "Load an existing script from microSD first.",
          false
        );
        return;
      }

      if (studio.hasUnsavedChanges()) {
        report(
          "Save or discard unsaved changes first.",
          false
        );
        return;
      }

      const entered = prompt(
        "Filename for the duplicate:",
        original.name.replace(
          /\.(duck|txt)$/,
          "_copy.$1"
        )
      );

      if (entered === null) return;

      const target = entered.trim();

      if (
        target.length > 40 ||
        target.includes("..") ||
        !/^[A-Za-z0-9_-][A-Za-z0-9_.-]*\.(duck|txt)$/.test(target) ||
        target === original.name
      ) {
        report("Invalid duplicate filename.", false);
        return;
      }

      if (!confirm(
        `Duplicate ${original.name} as ${target}?`
      )) {
        return;
      }

      button.disabled = true;
      report("Duplicating script...", true);

      try {
        const params = new URLSearchParams({
          source: original.name,
          target,
          expected: fingerprint(original.original)
        });

        const response = await fetch(
          `/api/script/duplicate?${params}`,
          { method: "POST" }
        );

        const result = await response.text();

        if (!response.ok) {
          report(result, false);
          return;
        }

        // Open the new duplicate in the editor.
        filename.value = target;

        const loadButton =
          document.getElementById("kb-load-sd");

        loadButton?.click();

        document
          .getElementById("kb-refresh-library")
          ?.click();

        report(result, true);

      } catch (error) {
        report(
          "Duplicate failed: " + error.message,
          false
        );
      } finally {
        button.disabled = false;
      }
    });
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeDuplicate
    );
  } else {
    initializeDuplicate();
  }
})();

/* =========================================
   kUSB SCRIPT STUDIO - DELETE v0.6
   ========================================= */

(() => {
  "use strict";

  function fingerprint(text) {
    let hash = 0x811c9dc5;

    for (const byte of new TextEncoder().encode(text)) {
      hash ^= byte;
      hash = Math.imul(hash, 0x01000193) >>> 0;
    }

    return hash.toString(16).padStart(8, "0");
  }

  function initializeDelete() {
    const button =
      document.getElementById("kb-delete-sd");

    const filename =
      document.getElementById("kb-filename");

    const message =
      document.getElementById("kb-message");

    if (!button || !filename || !message) {
      return;
    }

    function report(text, success) {
      message.textContent = text;
      message.dataset.kind =
        success ? "success" : "error";
    }

    button.addEventListener("click", async () => {
      const studio = window.kusbStudio;

      if (!studio) {
        report("Studio unavailable.", false);
        return;
      }

      const original = studio.getBaseline();

      // Only allow deleting scripts loaded from SD.
      if (
        original.source !== "sd" ||
        original.name !== filename.value.trim()
      ) {
        report(
          "Open an existing SD script first.",
          false
        );
        return;
      }

      if (studio.hasUnsavedChanges()) {
        report(
          "Save or discard unsaved changes first.",
          false
        );
        return;
      }

      // Require the exact filename as confirmation.
      const confirmation = prompt(
        `Type "${original.name}" to confirm deletion:`
      );

      if (confirmation === null) {
        return;
      }

      if (confirmation !== original.name) {
        report(
          "Deletion cancelled: filename does not match.",
          false
        );
        return;
      }

      if (!confirm(
        `Move ${original.name} into the recovery folder?`
      )) {
        return;
      }

      button.disabled = true;
      report("Moving script to recovery...", true);

      try {
        const params = new URLSearchParams({
          name: original.name,
          expected: fingerprint(original.original)
        });

        const response = await fetch(
          `/api/script/delete?${params}`,
          {
            method: "POST"
          }
        );

        const result = await response.text();

        if (!response.ok) {
          report(result, false);
          return;
        }

        // Reset editor after successful deletion.
        document
          .getElementById("kb-new")
          ?.click();

        // Refresh the Device Library.
        document
          .getElementById("kb-refresh-library")
          ?.click();

        report(result, true);

      } catch (error) {
        report(
          "Delete failed: " + error.message,
          false
        );
      } finally {
        button.disabled = false;
      }
    });
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeDelete
    );
  } else {
    initializeDelete();
  }
})();


/* =========================================
   kUSB SCRIPT STUDIO - RECOVERY v0.7
   ========================================= */

(() => {
  "use strict";

  function initializeRecovery() {
    const container =
      document.getElementById("kb-recovery-library");

    const refreshButton =
      document.getElementById("kb-refresh-recovery");

    const message =
      document.getElementById("kb-message");

    if (!container || !refreshButton || !message) {
      return;
    }

    function report(text, success) {
      message.textContent = text;
      message.dataset.kind =
        success ? "success" : "error";
    }

    async function refreshRecovery() {
      refreshButton.disabled = true;
      container.textContent = "Loading recovery...";

      try {
        const response = await fetch("/api/deleted", {
          cache: "no-store"
        });

        if (!response.ok) {
          throw new Error(`HTTP ${response.status}`);
        }

        const data = await response.json();

        if (!Array.isArray(data.scripts)) {
          throw new Error("Invalid recovery response");
        }

        container.replaceChildren();

        if (data.scripts.length === 0) {
          const empty = document.createElement("div");

          empty.className = "kb-library-empty";
          empty.textContent = "No deleted scripts";

          container.appendChild(empty);
          return;
        }

        for (const script of data.scripts) {
          const button = document.createElement("button");

          button.type = "button";
          button.textContent =
            `Restore ${script.name} (${script.size} B)`;

          button.addEventListener("click", async () => {
            if (!confirm(
              `Restore ${script.name} to the Device Library?`
            )) {
              return;
            }

            button.disabled = true;

            try {
              const response = await fetch(
                "/api/script/restore?name=" +
                  encodeURIComponent(script.name),
                {
                  method: "POST"
                }
              );

              const result = await response.text();

              report(result, response.ok);

              if (response.ok) {
                await refreshRecovery();

                document
                  .getElementById("kb-refresh-library")
                  ?.click();
              }
            } catch (error) {
              report(
                "Restore failed: " + error.message,
                false
              );
            } finally {
              button.disabled = false;
            }
          });

          container.appendChild(button);
        }

        if (data.truncated) {
          const notice = document.createElement("div");

          notice.className = "kb-library-empty";
          notice.textContent =
            "Only part of the recovery library is shown.";

          container.appendChild(notice);
        }

      } catch (error) {
        container.textContent =
          `Recovery unavailable: ${error.message}`;

      } finally {
        refreshButton.disabled = false;
      }
    }

    refreshButton.addEventListener(
      "click",
      refreshRecovery
    );

    refreshRecovery();
  }

  if (document.readyState === "loading") {
    document.addEventListener(
      "DOMContentLoaded",
      initializeRecovery
    );
  } else {
    initializeRecovery();
  }
})();

/* HW06 physical selection: saves intent, never arms or runs remotely. */
(() => {
  "use strict";
  function start() {
    const button = document.getElementById("kb-select-device");
    const message = document.getElementById("kb-message");
    if (!button || !message) return;
    button.addEventListener("click", async () => {
      const studio = window.kusbStudio;
      const base = studio?.getBaseline?.();
      if (!base || base.source !== "sd" || studio.hasUnsavedChanges()) {
        message.textContent = "Load a saved script and save any changes before selecting.";
        message.dataset.kind = "error";
        return;
      }
      if (!confirm(`Select ${base.name} for a future physical BOOT run?`)) return;
      button.disabled = true;
      try {
        const response = await fetch(
          "/api/script/select?name=" + encodeURIComponent(base.name),
          { method: "POST", cache: "no-store" }
        );
        const result = await response.text();
        if (!response.ok) throw new Error(result);
        message.textContent = `Selected ${base.name}. Hold BOOT on kUSB to execute locally.`;
        message.dataset.kind = "success";
        await refreshStatus();
      } catch (error) {
        message.textContent = `Selection failed: ${error.message}`;
        message.dataset.kind = "error";
      } finally {
        button.disabled = false;
      }
    });
  }
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", start);
  } else start();
})();
)KUSBWWW48014";
const char* find(const char* path) {
    if (!strcmp(path, "/www/index.html")) return index;
    if (!strcmp(path, "/www/style.css")) return css;
    if (!strcmp(path, "/www/app.js")) return js;
    return nullptr;
}
}}
#else
namespace kusb { namespace web_assets { const char* find(const char*) { return nullptr; }}}
#endif
