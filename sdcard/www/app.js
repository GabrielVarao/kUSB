
"use strict";

let currentSelected = "";
let previewRequestId = 0;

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

async function previewScript(filename) {
  const requestId = ++previewRequestId;

  const filenameElement =
    document.getElementById("preview-filename");

  const previewElement =
    document.getElementById("script-preview");

  filenameElement.textContent = filename;
  previewElement.textContent = "Loading script...";

  try {
    const url =
      "/api/script?name=" +
      encodeURIComponent(filename);

    const response = await fetch(url, {
      cache: "no-store"
    });

    const content = await response.text();

    if (requestId !== previewRequestId) {
      return;
    }

    if (!response.ok) {
      throw new Error(content);
    }

    // Never interpret script content as HTML.
    previewElement.textContent = content;

  } catch (error) {
    if (requestId !== previewRequestId) {
      return;
    }

    previewElement.textContent =
      "Preview error: " + error.message;
  }
}

refreshStatus();
refreshScripts();

setInterval(refreshStatus, 1500);
setInterval(refreshScripts, 5000);
