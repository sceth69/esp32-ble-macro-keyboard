/**
 * ESP32 BLE Macro Keyboard & Web Remote
 *
 * Acts as a Bluetooth Low Energy (BLE) HID keyboard controlled from a
 * browser-based Web UI or REST API over Wi-Fi. Designed for developer
 * automation, macro shortcuts, and authorized system administration.
 *
 * Dependencies:
 *  - ESP32-BLE-Keyboard (T-vK/ESP32-BLE-Keyboard)
 */

#include <Arduino.h>
#include <BleKeyboard.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "config.h"

BleKeyboard bleKeyboard(BLE_DEVICE_NAME, BLE_DEVICE_MANUFACTURER, 100);
WebServer server(80);

bool isApMode = false;
uint16_t keystrokeDelayMs = 15;  // Adjustable typing delay between characters
unsigned long lastButtonPress = 0;

// ---------------------------------------------------------------------------
// Pre-configured Macros
// ---------------------------------------------------------------------------

enum class MacroAction {
  OPEN_LINUX_TERMINAL,
  OPEN_WIN_RUN,
  LINUX_SYSINFO,
  GIT_STATUS,
  LOCK_SCREEN_LINUX,
  CUSTOM_GREETING
};

struct MacroDef {
  uint8_t id;
  const char* name;
  const char* description;
  MacroAction action;
};

const MacroDef macros[] = {
    {0, "Open Terminal (Linux)", "Ctrl+Alt+T", MacroAction::OPEN_LINUX_TERMINAL},
    {1, "Open Run Dialog (Win)", "Win+R", MacroAction::OPEN_WIN_RUN},
    {2, "Linux System Info", "Types uname -a && uptime + Enter", MacroAction::LINUX_SYSINFO},
    {3, "Git Status", "Types git status + Enter", MacroAction::GIT_STATUS},
    {4, "Lock Screen (Linux)", "Super+L", MacroAction::LOCK_SCREEN_LINUX},
    {5, "Hello Macro", "Types a test string", MacroAction::CUSTOM_GREETING},
};
constexpr size_t MACRO_COUNT = sizeof(macros) / sizeof(macros[0]);

// ---------------------------------------------------------------------------
// Embedded Web UI
// ---------------------------------------------------------------------------
const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 BLE Macro Pad</title>
  <style>
    :root {
      --bg: #0f172a;
      --card: #1e293b;
      --border: #334155;
      --text: #f1f5f9;
      --muted: #94a3b8;
      --accent: #38bdf8;
      --ok: #22c55e;
      --warn: #f59e0b;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: system-ui, -apple-system, sans-serif;
      background: var(--bg);
      color: var(--text);
      padding: 1.5rem;
      max-width: 860px;
      margin: 0 auto;
    }
    header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      flex-wrap: wrap;
      gap: 0.75rem;
      margin-bottom: 1.5rem;
    }
    h1 { font-size: 1.45rem; }
    .badges { display: flex; gap: 0.5rem; flex-wrap: wrap; }
    .badge {
      font-size: 0.8rem;
      padding: 0.3rem 0.75rem;
      border-radius: 999px;
      background: var(--card);
      border: 1px solid var(--border);
      color: var(--muted);
    }
    .badge.ok { color: var(--ok); border-color: var(--ok); }
    .badge.warn { color: var(--warn); border-color: var(--warn); }
    .card {
      background: var(--card);
      border: 1px solid var(--border);
      border-radius: 12px;
      padding: 1.15rem;
      margin-bottom: 1.25rem;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(230px, 1fr));
      gap: 0.9rem;
      margin-bottom: 1.25rem;
    }
    .macro-title { font-weight: 600; margin-bottom: 0.25rem; }
    .macro-desc { font-size: 0.8rem; color: var(--muted); margin-bottom: 0.85rem; }
    button {
      cursor: pointer;
      border: none;
      border-radius: 8px;
      padding: 0.55rem 0.95rem;
      font-weight: 600;
      font-size: 0.85rem;
      background: var(--accent);
      color: #0f172a;
      transition: opacity 0.15s;
    }
    button:hover { opacity: 0.88; }
    button:disabled { opacity: 0.4; cursor: not-allowed; }
    .row { display: flex; gap: 0.6rem; flex-wrap: wrap; align-items: center; }
    input[type="text"], input[type="number"] {
      background: var(--bg);
      color: var(--text);
      border: 1px solid var(--border);
      border-radius: 8px;
      padding: 0.55rem 0.75rem;
      font-size: 0.9rem;
    }
    input[type="text"] { flex: 1; min-width: 200px; }
    input[type="number"] { width: 85px; }
    label { font-size: 0.85rem; color: var(--muted); display: flex; align-items: center; gap: 0.35rem; }
    #log { font-size: 0.82rem; color: var(--muted); margin-top: 0.65rem; min-height: 1.2em; }
  </style>
</head>
<body>
  <header>
    <h1>ESP32 BLE Macro Keyboard</h1>
    <div class="badges">
      <span class="badge" id="wifi-badge">Wi-Fi: --</span>
      <span class="badge warn" id="ble-badge">BLE: Waiting...</span>
    </div>
  </header>

  <div class="card">
    <div class="macro-title" style="margin-bottom:0.6rem;">Custom Command / Text Runner</div>
    <div class="row">
      <input type="text" id="cmd-input" placeholder="Type text or terminal command..." />
      <label><input type="checkbox" id="cmd-enter" checked /> Press Enter</label>
      <label>Delay (ms): <input type="number" id="delay-ms" value="15" min="0" max="200" /></label>
      <button id="send-btn" onclick="sendCustom()">Send</button>
    </div>
    <div id="log"></div>
  </div>

  <div class="grid" id="macro-grid"></div>

  <script>
    let bleReady = false;

    async function refresh() {
      try {
        const res = await fetch('/api/status');
        const data = await res.json();
        bleReady = data.ble_connected;

        document.getElementById('wifi-badge').textContent = `${data.mode}: ${data.ip}`;
        const bleEl = document.getElementById('ble-badge');
        bleEl.textContent = bleReady ? 'BLE: Connected' : 'BLE: Waiting for pair';
        bleEl.className = `badge ${bleReady ? 'ok' : 'warn'}`;
        document.getElementById('send-btn').disabled = !bleReady;

        const grid = document.getElementById('macro-grid');
        grid.innerHTML = '';
        data.macros.forEach(m => {
          const card = document.createElement('div');
          card.className = 'card';
          card.style.marginBottom = '0';
          card.innerHTML = `
            <div class="macro-title">${m.name}</div>
            <div class="macro-desc">${m.description}</div>
            <button ${bleReady ? '' : 'disabled'} onclick="runMacro(${m.id})">Run Macro</button>
          `;
          grid.appendChild(card);
        });
      } catch {
        document.getElementById('wifi-badge').textContent = 'Offline';
      }
    }

    async function runMacro(id) {
      const delay = document.getElementById('delay-ms').value || 15;
      const res = await fetch(`/api/macro?id=${id}&delay=${delay}`, { method: 'POST' });
      const data = await res.json();
      document.getElementById('log').textContent = data.message || data.error || 'Done';
    }

    async function sendCustom() {
      const text = document.getElementById('cmd-input').value;
      if (!text) return;
      const enter = document.getElementById('cmd-enter').checked ? 1 : 0;
      const delay = document.getElementById('delay-ms').value || 15;
      const params = new URLSearchParams({ text, enter, delay });
      const res = await fetch(`/api/type?${params.toString()}`, { method: 'POST' });
      const data = await res.json();
      document.getElementById('log').textContent = data.message || data.error || 'Sent';
    }

    refresh();
    setInterval(refresh, 2000);
  </script>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
// BLE Typing Helpers
// ---------------------------------------------------------------------------

/** Types a string character-by-character with configurable inter-key delay. */
void typeWithDelay(const String& text, bool pressEnter, uint16_t delayMs) {
  for (size_t i = 0; i < text.length(); i++) {
    bleKeyboard.print(text[i]);
    if (delayMs > 0) delay(delayMs);
  }
  if (pressEnter) {
    bleKeyboard.write(KEY_RETURN);
  }
}

/** Sends a modifier + key combination cleanly. */
void sendCombo(uint8_t mod1, uint8_t key, uint8_t mod2 = 0) {
  bleKeyboard.press(mod1);
  if (mod2 != 0) bleKeyboard.press(mod2);
  bleKeyboard.press(key);
  delay(80);
  bleKeyboard.releaseAll();
}

/** Executes one of the predefined macros by ID. */
bool executeMacro(uint8_t id, uint16_t delayMs) {
  for (size_t i = 0; i < MACRO_COUNT; i++) {
    if (macros[i].id != id) continue;

    switch (macros[i].action) {
      case MacroAction::OPEN_LINUX_TERMINAL:
        sendCombo(KEY_LEFT_CTRL, 't', KEY_LEFT_ALT);
        break;
      case MacroAction::OPEN_WIN_RUN:
        sendCombo(KEY_LEFT_GUI, 'r');
        break;
      case MacroAction::LINUX_SYSINFO:
        typeWithDelay("uname -a && uptime", true, delayMs);
        break;
      case MacroAction::GIT_STATUS:
        typeWithDelay("git status", true, delayMs);
        break;
      case MacroAction::LOCK_SCREEN_LINUX:
        sendCombo(KEY_LEFT_GUI, 'l');
        break;
      case MacroAction::CUSTOM_GREETING:
        typeWithDelay("Hello from ESP32 BLE Macro Keyboard!", true, delayMs);
        break;
    }
    return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// HTTP Handlers
// ---------------------------------------------------------------------------

void handleRoot() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void handleStatus() {
  String json = "{";
  json += "\"ble_connected\":" + String(bleKeyboard.isConnected() ? "true" : "false") + ",";
  json += "\"mode\":\"" + String(isApMode ? "AP" : "STA") + "\",";
  json += "\"ip\":\"" + (isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) + "\",";
  json += "\"macros\":[";
  for (size_t i = 0; i < MACRO_COUNT; i++) {
    if (i > 0) json += ",";
    json += "{\"id\":" + String(macros[i].id);
    json += ",\"name\":\"" + String(macros[i].name) + "\"";
    json += ",\"description\":\"" + String(macros[i].description) + "\"}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handleMacro() {
  if (!bleKeyboard.isConnected()) {
    server.send(503, "application/json", "{\"error\":\"BLE keyboard is not connected\"}");
    return;
  }
  if (!server.hasArg("id")) {
    server.send(400, "application/json", "{\"error\":\"Missing 'id' parameter\"}");
    return;
  }

  uint8_t id = static_cast<uint8_t>(server.arg("id").toInt());
  uint16_t delayMs = server.hasArg("delay") ? server.arg("delay").toInt() : keystrokeDelayMs;

  if (!executeMacro(id, delayMs)) {
    server.send(404, "application/json", "{\"error\":\"Unknown macro id\"}");
    return;
  }
  server.send(200, "application/json", "{\"message\":\"Macro executed\"}");
}

void handleType() {
  if (!bleKeyboard.isConnected()) {
    server.send(503, "application/json", "{\"error\":\"BLE keyboard is not connected\"}");
    return;
  }
  if (!server.hasArg("text")) {
    server.send(400, "application/json", "{\"error\":\"Missing 'text' parameter\"}");
    return;
  }

  String text = server.arg("text");
  bool enter = server.hasArg("enter") ? (server.arg("enter") == "1" || server.arg("enter") == "true") : true;
  uint16_t delayMs = server.hasArg("delay") ? server.arg("delay").toInt() : keystrokeDelayMs;

  typeWithDelay(text, enter, delayMs);
  server.send(200, "application/json", "{\"message\":\"Text sent via BLE\"}");
}

// ---------------------------------------------------------------------------
// Setup & Loop
// ---------------------------------------------------------------------------

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    isApMode = false;
    Serial.print("Connected! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    isApMode = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, strlen(AP_PASSWORD) >= 8 ? AP_PASSWORD : nullptr);
    Serial.print("Started AP '");
    Serial.print(AP_SSID);
    Serial.print("' at IP: ");
    Serial.println(WiFi.softAPIP());
  }

  if (MDNS.begin(MDNS_HOST)) {
    Serial.printf("mDNS active: http://%s.local\n", MDNS_HOST);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIGGER_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  bleKeyboard.begin();
  initWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/macro", HTTP_POST, handleMacro);
  server.on("/api/type", HTTP_POST, handleType);
  server.onNotFound([]() {
    server.send(404, "application/json", "{\"error\":\"Not found\"}");
  });

  server.begin();
  Serial.println("BLE Macro Keyboard & HTTP server ready.");
}

void loop() {
  server.handleClient();

  // Mirror BLE connection state onto the built-in LED
  digitalWrite(LED_PIN, bleKeyboard.isConnected() ? HIGH : LOW);

  // Physical BOOT button (GPIO 0) triggers Macro 0 with debounce
  if (digitalRead(TRIGGER_PIN) == LOW && millis() - lastButtonPress > 800) {
    lastButtonPress = millis();
    if (bleKeyboard.isConnected()) {
      executeMacro(0, keystrokeDelayMs);
      Serial.println("Physical trigger: Macro 0 executed.");
    }
  }
}
