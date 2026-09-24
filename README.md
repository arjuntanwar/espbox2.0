# ESP32 Remote Pro

A multi-purpose ESP32-based handheld remote featuring WiFi deauthentication testing, BLE keyboard emulation, motion sensing, IR remote control, and retro games — all controlled through a 128x64 OLED display and 5 physical buttons.

> ⚠️ **DISCLAIMER**: The deauther functionality is provided **for educational purposes only**. Unauthorized WiFi deauthentication attacks are **illegal** in most jurisdictions. Only use this on networks you own or have explicit written permission to test. The author is not responsible for any misuse.

---

## ✨ Features

- 🎮 **5 Modes** selectable via OLED menu
- 📡 **Deauther Mode** — Scan & deauth WiFi networks (educational)
- ⌨️ **BLE Remote** — Emulate a Bluetooth keyboard to control a PC
- 📊 **MPU6050 Sensor** — Live accelerometer, gyroscope, and temperature readings
- 📺 **IR Remote** — Learn, store, send, and blast IR codes (NEC)
- 🕹️ **Games** — Snake, Pong, Tetris, Flappy Bird, and Maze
- 🌐 **Web Server** — Monitor status from a browser
- 🔘 **5-Button Navigation** with debounce + long-press support

---

## 🧰 Hardware Requirements

| Component | Quantity | Notes |
|-----------|----------|-------|
| ESP32 (WROOM-32 recommended) | 1 | Dual-core with BLE + WiFi |
| SSD1306 OLED 128x64 (I2C) | 1 | Address `0x3C` |
| MPU6050 (I2C) | 1 | Address `0x68` or `0x69` |
| IR LED + driver transistor | 1 | For IR transmit |
| IR Receiver (e.g. VS1838B) | 1 | For IR learning |
| Push buttons | 5 | Momentary, normally open |
| Resistors (10kΩ) | 2 | **Required** for BTN_LEFT & BTN_RIGHT (input-only pins) |
| Breadboard + jumper wires | — | — |

---

## 🔌 Wiring / Pinout

### I2C Bus (shared by OLED & MPU6050)

| Signal | ESP32 Pin |
|--------|-----------|
| SDA | GPIO **4** |
| SCL | GPIO **5** |

### Buttons

| Function | ESP32 Pin | Notes |
|----------|-----------|-------|
| NEXT | GPIO **33** | Has internal pull-up |
| SELECT | GPIO **32** | Has internal pull-up |
| BACK | GPIO **25** | Has internal pull-up |
| LEFT | GPIO **34** | ⚠️ Input-only — needs external 10kΩ pull-up to 3.3V |
| RIGHT | GPIO **36** | ⚠️ Input-only — needs external 10kΩ pull-up to 3.3V |

### IR

| Signal | ESP32 Pin |
|--------|-----------|
| IR Send (LED) | GPIO **26** |
| IR Receive | GPIO **35** |

### Button Functions

| Button | Short Press | Long Press (>1s) |
|--------|-------------|-------------------|
| NEXT | Next item / Down (Snake) | — |
| SELECT | Confirm / Action | — |
| BACK | Back / Menu | **Exit to mode selector** |
| LEFT | Previous / Move left | Pause game |
| RIGHT | Next / Move right | Pause game |

---

## 📦 Software Dependencies

Install these libraries via the Arduino Library Manager:

| Library | Author | Purpose |
|---------|--------|---------|
| `Adafruit SSD1306` | Adafruit | OLED display |
| `Adafruit GFX Library` | Adafruit | Graphics primitives |
| `Adafruit MPU6050` | Adafruit | Motion sensor |
| `Adafruit Unified Sensor` | Adafruit | Sensor abstraction |
| `ESP32 BLE Keyboard` | T-vK | BLE HID keyboard |
| `IRremoteESP8266` | crankyoldgit | IR send/receive |

### Arduino IDE Setup

1. Install **Arduino IDE 2.x**
2. Add ESP32 board support:
   - File → Preferences → Additional Board Manager URLs:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Tools → Board → Boards Manager → search **esp32** → install
3. Select board: **ESP32 Dev Module**
4. Set partition scheme: **Huge APP (3MB No OTA/1MB SPIFFS)** (required — the sketch is large)

---

## 🚀 Getting Started

1. **Clone the repo**
   ```bash
   git clone https://github.com/yourusername/esp32-remote-pro.git
   cd esp32-remote-pro
   ```

2. **Open the sketch** in Arduino IDE (`esp32_remote_pro.ino`)

3. **Install libraries** (see table above)

4. **Wire up** the hardware per the pinout tables

5. **Select board**: `Tools → Board → ESP32 Arduino → ESP32 Dev Module`

6. **Upload** the sketch

7. **Power on** — you'll see the boot splash, then the mode selector

---

## 🎮 Usage Guide

### Mode Selector
Use **NEXT/LEFT/RIGHT** to scroll, **SELECT** to enter a mode.

### 📡 Deauther Mode
```
Deauther
├── WiFi Tools
│   ├── Scan Networks     ← find nearby APs
│   ├── Network List      ← browse scanned APs
│   ├── Attack Selected   ← deauth a single AP
│   ├── Attack All        ← deauth all channels
│   └── < Back
├── Status                ← live attack info
└── Settings              ← AP SSID / password info
```
- Connect to WiFi AP `ESP32-Deauther` (password: `esp32wroom32`)
- Open `http://192.168.4.1` in a browser to view status

### ⌨️ BLE Remote Mode
1. Pair your PC with `ESP32 Remote Pro`
2. Navigate the menu:
   - **Media** — play/pause, next/prev, volume, mute, stop
   - **Applications** — launch Chrome, Brave, VLC via Win+R
   - **System** — lock, sleep, shutdown, volume
   - **Unlock Laptop** — sends stored password + Enter
   - **Camera** — open Windows Camera / OBS, capture

> Change the unlock password in the code: `const char* unlockPassword = "7067";`

### 📊 MPU6050 Sensor Mode
- **Accelerometer** — X/Y/Z in m/s² with magnitude bar
- **Gyroscope** — X/Y/Z in rad/s
- **Temperature** — °C and °F with bar
- **Calibrate** — place flat, press SELECT to zero offsets

### 📺 IR Remote Mode
- **Learn IR** — point any remote at the receiver, press a key
- **Send Stored** — browse saved codes, press SELECT to send
- **Random Send** — fire a random NEC code
- **Blast** — send 10 random codes rapidly
- **Clear Codes** — wipe all stored codes (max 10)

### 🕹️ Games Mode

| Game | Controls |
|------|----------|
| **Snake** | RIGHT/LEFT/NEXT/SELECT = direction, BACK = exit |
| **Pong** | NEXT = up, SELECT = down, LEFT = boost |
| **Tetris** | RIGHT/LEFT = move, NEXT = drop, SELECT = rotate |
| **Flappy Bird** | SELECT/NEXT/RIGHT = jump |
| **Maze** | Arrows = move, reach the X |

BACK exits to game menu; long-press BACK exits Games mode entirely.

---

## ⚙️ Configuration

Edit these `#define`s at the top of the sketch:

```cpp
// Display
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C
#define OLED_SDA 4
#define OLED_SCL 5

// IR
#define IR_SEND_PIN 26
#define IR_RECV_PIN 35
#define MAX_CODES 10

// Buttons
#define BTN_NEXT   33
#define BTN_SELECT 32
#define BTN_BACK   25
#define BTN_LEFT   34
#define BTN_RIGHT  36

// Deauther AP
#define AP_SSID "ESP32-Deauther"
#define AP_PASS "esp32wroom32"
#define NUM_FRAMES_PER_DEAUTH 16
#define CHANNEL_MAX 13
#define MAX_NETWORKS 20

// BLE
BleKeyboard bleKeyboard("ESP32 Remote Pro", "ESP32", 100);
const char* unlockPassword = "7067";
```

---

## 🌐 Web Interface

When in Deauther mode, connect to the AP and open `http://192.168.4.1`:

```
ESP32 Remote Pro
Mode: Deauther
Deauth Active: YES
Eliminated: 42
MPU6050: Present
IR Codes: 3
```

---

## 🐛 Troubleshooting

| Problem | Fix |
|---------|-----|
| OLED blank | Check I2C address (try `0x3D`); verify SDA=4, SCL=5 |
| MPU6050 not found | Check address (0x68 vs 0x69); verify wiring |
| LEFT/RIGHT buttons unresponsive | Add external 10kΩ pull-ups to 3.3V (pins 34/36 have no internal pull-up) |
| BLE not pairing | Ensure no other BLE keyboard is connected; reboot PC Bluetooth |
| IR not sending | IR LED needs a transistor driver — GPIO cannot source enough current |
| Sketch too big | Set partition scheme to **Huge APP** |
| Deauth not working | Some APs are resilient; try `reason = 7` or higher frame count |
| Games too fast/slow | Tune `gameUpdateDelay` (default 150ms) |

---

## ⚠️ Legal & Ethical Notice

This project includes WiFi deauthentication functionality. **Deauthentication attacks are illegal** under laws including:

- 🇺🇸 FCC / CFAA (US)
- 🇬🇧 Computer Misuse Act (UK)
- 🇪🇺 Similar laws across the EU
- 🇮🇳 IT Act (India)

**Only use this on networks you own** or have **explicit written authorization** to test. The author assumes **no liability** for misuse. This code is published for **security research and education**.

---

## 📁 Project Structure

```
esp32-remote-pro/
├── esp32_remote_pro.ino   # Main sketch
├── README.md              # This file
└── LICENSE                # MIT (or your choice)
```

---

## 🛠️ Roadmap / Ideas

- [ ] Save IR codes to SPIFFS/NVS (persist across reboots)
- [ ] Save WiFi scan results to file
- [ ] Add more games (Breakout, Space Invaders)
- [ ] Add MPU6050-based gesture controls
- [ ] Add battery voltage monitoring
- [ ] Add sound via buzzer
- [ ] Refactor into multiple .ino/.h files
- [ ] Add OTA update support

---

## 🤝 Contributing

1. Fork the repo
2. Create a feature branch: `git checkout -b feature/my-feature`
3. Commit changes: `git commit -m "Add my feature"`
4. Push: `git push origin feature/my-feature`
5. Open a Pull Request

Please keep PRs focused and test on real hardware before submitting.

---

## 📜 License

MIT License — see [LICENSE](LICENSE) for details.

**Exception**: The deauther functionality is provided **strictly for educational use**. Redistribution for malicious purposes is prohibited.

---

## 🙏 Credits

- [Adafruit](https://github.com/adafruit) — SSD1306 & MPU6050 libraries
- [T-vK](https://github.com/T-vK/ESP32-BLE-Keyboard) — ESP32 BLE Keyboard
- [crankyoldgit](https://github.com/crankyoldgit/IRremoteESP8266) — IRremoteESP8266
- [Spacehuhn](https://github.com/SpacehuhnTech) — Deauther inspiration
- Espressif — ESP32 Arduino core

---

## ⭐ Support

If this project helped you, please ⭐ star the repo and share it with others!

For questions, open an issue or reach out on:
- 🐦 Twitter/X: [@yourhandle](https://twitter.com/yourhandle)
- 💬 Discord: [your invite link]

---

**Made with ❤️ and a lot of caffeine** ☕
