#pragma once

// Wi-Fi credentials (Station mode)
// If connection fails, the ESP32 falls back to Access Point mode.
constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";

// Fallback Access Point credentials
constexpr char AP_SSID[]     = "ESP32-MacroPad";
constexpr char AP_PASSWORD[] = "esp32macro";  // Min 8 chars, or "" for open AP

// mDNS hostname -> http://esp32-macropad.local
constexpr char MDNS_HOST[] = "esp32-macropad";

// Bluetooth device name shown when pairing
constexpr char BLE_DEVICE_NAME[]         = "ESP32 Macro Keyboard";
constexpr char BLE_DEVICE_MANUFACTURER[] = "ESP32-DIY";

// Wi-Fi connection timeout before falling back to AP mode (ms)
constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 10000;

// Physical trigger button (GPIO 0 = built-in BOOT button on most ESP32 boards)
constexpr int TRIGGER_PIN = 0;

// Built-in status LED (GPIO 2 on most ESP32 DevKit boards)
constexpr int LED_PIN = 2;
