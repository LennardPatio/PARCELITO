const escapeHtml = (s) =>
  String(s ?? "").replace(
    /[&<>"']/g,
    (c) =>
      ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" })[
        c
      ],
  );

function formatPhilippineTime(value) {
  if (!value) return "—";

  const date = new Date(value);

  if (Number.isNaN(date.getTime())) {
    return value;
  }

  return date.toLocaleString("en-PH", {
    timeZone: "Asia/Manila",
    year: "numeric",
    month: "short",
    day: "numeric",
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
    hour12: true,
  });
}

function openTab(event, tabId) {
  document
    .querySelectorAll(".tab-panel")
    .forEach((e) => e.classList.remove("active"));
  document
    .querySelectorAll(".tab-btn")
    .forEach((e) => e.classList.remove("active"));
  document.getElementById(tabId).classList.add("active");
  event.currentTarget.classList.add("active");
}
async function jsonFetch(url, opts = {}) {
  const r = await fetch(url, { credentials: "same-origin", ...opts });
  if (r.status === 401) {
    location.href = "/login.html";
    throw Error("Please sign in");
  }
  const d = await r.json();
  if (!r.ok) throw Error(d.error || "HTTP " + r.status);
  return d;
}
let csrf = "";
let lastKnownEventId = 0;
let pendingCommand = null;

const COMMAND_CONFIRMATION_EVENTS = {
  AUTO: ["MODE_AUTO"],
  MAINTENANCE: ["MODE_MAINTENANCE"],
  SLEEP: ["SLEEP_STARTED"],
  WAKE: ["WAKE_COMPLETE"],
  CHECK: ["SENSOR_CHECK_COMPLETE"],
  TEST_LED_GREEN: ["TEST_LED_GREEN"],
  TEST_LED_RED: ["TEST_LED_RED"],
  TEST_BUZZER: ["TEST_BUZZER"],
};

function updateCommandConfirmation(events) {
  if (!pendingCommand) return;

  const expectedEvents = COMMAND_CONFIRMATION_EVENTS[pendingCommand.action] || [];
  const confirmed = events.find((event) => {
    const eventId = Number(event.id) || 0;
    const eventTime = Date.parse(event.happened_at || "");

    return (
      expectedEvents.includes(event.kind) &&
      eventId > pendingCommand.baselineEventId &&
      Number.isFinite(eventTime) &&
      eventTime >= pendingCommand.issuedAt - 3000
    );
  });

  if (confirmed) {
    document.querySelector("#commandResult").textContent =
      "Confirmed: " + pendingCommand.action + " (" + confirmed.kind + ")";
    pendingCommand = null;
  }
}
async function setup() {
  const data = await jsonFetch("/api/me");
  csrf = data.csrf;
  document
    .querySelector("header .real-time-display")
    .insertAdjacentHTML(
      "beforeend",
      '<a class="logout-link" href="/logout">Log out</a>',
    );
  await refresh();
  setInterval(refresh, 3000);
  setInterval(
    () =>
      (document.querySelector("#clock").textContent =
        new Date().toLocaleString()),
    1000,
  );
}
async function refresh() {
  try {
    const [s, h] = await Promise.all([
      jsonFetch("/api/status"),
      jsonFetch("/api/history"),
    ]);
    let x = s.status || {};
    const stale =
      !s.updated_at || Date.now() - Date.parse(s.updated_at) > 12000;
    document.querySelector("#connectivity").textContent = stale
      ? "Device offline / stale"
      : x.mode === "SLEEP"
        ? "Nano sleeping / readings cached"
        : "System online";
    document.querySelector("#parcelValue").textContent =
      x.parcel == null
        ? "--"
        : x.parcel === "DETECTED"
          ? "Detected"
          : "Not detected";
    document.querySelector("#weightValue").textContent =
      x.weight_g == null ? "--" : Number(x.weight_g).toFixed(1) + " g";
    document.querySelector("#lockValue").textContent = x.unlock_pulse
      ? "Unlocking"
      : "Pulse off";
    
document.querySelector("#securityValue").textContent =
  stale
    ? "Offline / Unknown"
    : x.alarm === true
      ? "ALERT"
      : x.alarm === false
        ? "Normal"
        : "Not monitored";
    document.querySelector("#currentMode").textContent = x.mode || "Unknown";
    document.querySelector("#lastContact").textContent =
      s.updated_at || "Never";
    document.querySelector("#sensorSummary").textContent =
      "IR: " +
      (x.parcel === "DETECTED" ? "Detected" : "Clear") +
      " | Door: " +
      (x.door === "OPEN" ? "Open" : "Closed") +
      " | Weight: " +
      (x.weight_g ?? "Not calibrated") +
      " g";
    const tbl = (arr, keys) =>
      '<table class="data-table"><thead><tr>' +
      keys.map((k) => "<th>" + escapeHtml(k) + "</th>").join("") +
      "</tr></thead><tbody>" +
      arr
        .map(
          (row) =>
            "<tr>" +
            keys.map((k) => "<td>" + escapeHtml(row[k]) + "</td>").join("") +
            "</tr>",
        )
        .join("") +
      "</tbody></table>";
    document.querySelector("#historyTable").innerHTML = tbl(
      h.logs.map((r) => {
        let p = {};
        try {
          p = JSON.parse(r.payload);
        } catch {}
        return {
          Time: r.happened_at,
          Mode: p.mode,
          Parcel: p.parcel === "DETECTED" ? "Yes" : "No",
          Weight: p.weight_g ?? "--",
        };
      }),
      ["Time", "Mode", "Parcel", "Weight"],
    );
    document.querySelector("#securityEvents").innerHTML = tbl(
      h.events.map((r) => ({ Time: r.happened_at, Event: r.kind })),
      ["Time", "Event"],
    );

    updateCommandConfirmation(h.events);
    lastKnownEventId = Math.max(
      lastKnownEventId,
      ...h.events.map((event) => Number(event.id) || 0),
      0,
    );

document.querySelector("#sleepHistory").innerHTML = tbl(
  h.sleeps.map((r) => ({
    Start: formatPhilippineTime(r.started_at),
    End: r.ended_at
      ? formatPhilippineTime(r.ended_at)
      : "Active",
    Seconds: r.seconds ?? "-",
  })),
  ["Start", "End", "Seconds"],
);

  } catch (e) {
    document.querySelector("#connectivity").textContent = "Dashboard error";
    console.error(e);
  }
}
async function sendDeviceCommand(action) {
  if (
    (action === "SLEEP" || action === "WAKE") &&
    !confirm(
      "Send " + action + " command? Ensure the wake hardware has been tested.",
    )
  )
    return;
  const el = document.querySelector("#commandResult");
  pendingCommand = {
    action,
    baselineEventId: lastKnownEventId,
    issuedAt: Date.now(),
  };
  el.textContent = "Sending " + action + " command...";

  try {
    let x = await jsonFetch("/api/command", {
      method: "POST",
      headers: { "Content-Type": "application/json", "X-CSRF-Token": csrf },
      body: JSON.stringify({ action }),
    });
    el.textContent =
      "Queued: " + x.queued + " (waiting for hardware confirmation...)";
  } catch (e) {
    pendingCommand = null;
    el.textContent = "Error: " + e.message;
  }
}
setup().catch(console.error);
