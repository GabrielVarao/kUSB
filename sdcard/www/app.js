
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
