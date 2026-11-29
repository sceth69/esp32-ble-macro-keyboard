# ESP32 BLE Macro Keyboard & Web Remote

Turn an ESP32 into a wireless **Bluetooth Low Energy (BLE) HID keyboard** controlled remotely from a browser Web UI or REST API over Wi-Fi.

> **Authorized Use Only:** This project is intended for personal workflow automation, accessibility shortcuts, and testing on systems you own or have explicit permission to manage.

## Features

- **BLE HID Keyboard** — Pairs with Linux, Windows, macOS, Android, or iOS as `ESP32 Macro Keyboard`.
- **Browser Web UI** — Dark-mode control panel with live BLE pairing status, one-click macros, custom command/text input, and adjustable keystroke delay.
- **REST API** — Trigger macros or send keystrokes via `curl` or scripts (`/api/status`, `/api/macro`, `/api/type`).
- **Wi-Fi STA + AP Fallback** — Connects to your router, or starts `ESP32-MacroPad` (`192.168.4.1`) if Wi-Fi is unavailable.
- **Physical Trigger** — Pressing the onboard `BOOT` button (`GPIO 0`) runs Macro 0 directly.

## Setup

### 1. Configure Wi-Fi
Edit [config.h](config.h) with your Wi-Fi credentials (or leave them as-is to use the fallback AP `ESP32-MacroPad`):

```cpp
constexpr char WIFI_SSID[]     = "YOUR_WIFI_SSID";
constexpr char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
```

### 2. Install Dependency & Flash
- **PlatformIO** (automatic dependency install):
  ```bash
  pio run -t upload
  pio device monitor
  ```
- **Arduino IDE**:
  1. Install the **ESP32 BLE Keyboard** library (`T-vK/ESP32-BLE-Keyboard`, v0.3.2+).
  2. Open `esp32-ble-macro-keyboard.ino`, select **ESP32 Dev Module**, and click **Upload**.

### 3. Pair & Use
1. On your target computer/phone, open Bluetooth settings and pair with **`ESP32 Macro Keyboard`**. (The onboard LED on `GPIO 2` turns solid when connected.)
2. Open `http://esp32-macropad.local` (or `http://192.168.4.1` in AP mode) in any browser.

## REST API

| Method | Endpoint | Description |
| --- | --- | --- |
| `GET` | `/api/status` | Returns BLE status, network mode/IP, and available macros |
| `POST` | `/api/macro?id=0&delay=15` | Executes a predefined macro by ID |
| `POST` | `/api/type?text=ls+-la&enter=1` | Types arbitrary text and optionally presses Enter |

### `curl` Examples

```bash
# Check BLE connection & list macros
curl http://esp32-macropad.local/api/status

# Trigger Macro 0 (Open Terminal on Linux)
curl -X POST "http://esp32-macropad.local/api/macro?id=0"

# Type a command and press Enter
curl -X POST "http://esp32-macropad.local/api/type" --data-urlencode "text=uname -a" -d "enter=1"
```

## License

MIT
