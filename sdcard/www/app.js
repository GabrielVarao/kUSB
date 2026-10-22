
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
      data.sdReady ? "READY" : "UNAVAILABLE";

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
        "DEFAULT_DELAY",
        "ENTER"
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
                /^(\s*)([A-Za-z_]+)(?=\s|$)/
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
