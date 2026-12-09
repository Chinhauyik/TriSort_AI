# TriSort AI: Single-Inlet 3-in-1 Smart Recycling Kiosk

**Universiti Sains Malaysia (USM) — School of Electrical and Electronic Engineering**  
**Course:** EEK425 / EEE424 / EEM425 Engineering Design (Academic Session 2026/2027)  
**Focus Area:** Sustainable Cities and Community Solutions (SDG 11 & SDG 12)  
**SULAM Community Partner:** SMK Alma, Pulau Pinang  

---

## Overview
**TriSort AI** is a low-cost (RM252.30 estimated / RM300 budget cap), single-inlet 3-in-1 smart recycling kiosk designed to eliminate manual sorting confusion and liquid cross-contamination in schools. Users deposit an item into a single inlet, and the kiosk autonomously classifies and routes clean recyclables into **Paper (Blue)**, **Glass (Brown)**, or **Plastic/Aluminium (Orange)**—while rejecting liquid-filled or wet items via a 3-sigma mass-anomaly veto.

---

## Key Features
- **Edge Vision Classification:** Runs an `int8`-quantized MobileNet model (96×96 input, trained via Edge Impulse) directly on an **ESP32-CAM** with zero cloud latency and full student privacy (no images uploaded).
- **Probabilistic Sensor Fusion & 3-Sigma Mass Veto:** Combines camera inference, inductive metal detection, optical LDR presence, and HX711 load-cell mass:
  $$P(\text{Class}) = w_{\text{cam}}P_{\text{cam}} + w_{\text{ind}}P_{\text{ind}} + w_{\text{mass}}P_{\text{mass}} + w_{\text{opt}}P_{\text{opt}}$$
  Items exceeding a 3-sigma mass deviation from their expected empty weight are automatically flagged as liquid-contaminated and rejected.
- **Single-Inlet Mechanical Routing:** Central V-groove drop shelf mounted on a 1 kg load cell paired with dual 3D-printed PLA diverter flaps actuated by high-torque **MG996R** servos on **608ZZ** bearings.
- **IoT Telemetry, Web Dashboard & Automated Alerts:** Three **HC-SR04** ultrasonic sensors monitor bin fill levels with 3-sample median filtering, syncing live volume, cumulative mass, impact stats, and door status to a **Firebase Realtime Database** bilingual (EN/BM) web dashboard (`index.html`) and sending automated **Telegram Bot** alerts to cleaning staff at **≥ 85% capacity or ≥ 5.0 kg**.
- **Hardware Safety Interlocks:** Dual cabinet door micro-limit switches wired in series cut actuator power and pause the controller immediately whenever maintenance doors are opened, automatically resetting cumulative bin mass once emptied bins are serviced.

---

## Performance Targets
- **Overall Sorting Accuracy:** > 90% (validated across 150 edge-case test drops via confusion matrix, Precision, Recall, and F1-score)
- **Liquid/Contamination Rejection Rate:** > 95%
- **Bin Full Alert Threshold:** ≥ 85% capacity or ≥ 5.0 kg cumulative mass

---

## Hardware Pin Configuration (ESP32 DOIT DevKit V1)

| Component | Pin / Signal | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **SSD1306 OLED (0.91" I2C, 128×32)** | SDA / SCL | `21` / `22` | 3.3V logic, I2C addr `0x3C` |
| **HX711 + 1 kg Load Cell** | DT / SCK | `18` / `19` | 3.3V logic |
| **Ultrasonic — Paper (Blue)** | TRIG / ECHO | `25` / `35` | 1kΩ/2kΩ divider on ECHO |
| **Ultrasonic — Glass (Brown)** | TRIG / ECHO | `26` / `36` | 1kΩ/2kΩ divider on ECHO |
| **Ultrasonic — Plastic (Orange)** | TRIG / ECHO | `33` / `39` | 1kΩ/2kΩ divider on ECHO |
| **Diverter Servo 1 (MG996R)** | PWM | `13` | External 5V–6V + Common GND |
| **Trapdoor Servo (MG996R)** | PWM | `14` | External 5V–6V + Common GND |
| **Diverter Servo 2 (MG996R)** | PWM | `32` | External 5V–6V + Common GND |
| **Optical LDR Sensor** | Analog Out | `34` | Input-only ADC1 (Wi-Fi safe) |
| **Inductive Proximity (M12)** | Signal Out | `27` | `INPUT_PULLUP` (3.3V-safe NPN) |
| **ESP32-CAM (UART2)** | RX2 / TX2 | `16` / `17` | 115200 baud, cross-connect TX/RX |
| **Buzzer** | Signal | `4` | Audio feedback (`OK` / `REJECT`) |
| **Door Safety Limit Switches** | Sense | `23` | `INPUT_PULLUP` + series motor power cut |

---

## Project Structure (PlatformIO)
```text
TriSort_AI/
├── include/
│   ├── config.h          # GPIO pin definitions, servo angles & bin thresholds
│   ├── secrets.h         # Wi-Fi, Telegram Bot & Firebase RTDB credentials (gitignored)
│   ├── oled_ui.h         # 0.91" (128x32) SSD1306 OLED UI declarations
│   ├── ultrasonic.h      # HC-SR04 fill-level sensing declarations
│   └── comms.h           # Wi-Fi, Telegram Bot & Firebase RTDB declarations
├── src/
│   ├── main.cpp          # Main firmware controller & telemetry loop
│   ├── oled_ui.cpp
│   ├── ultrasonic.cpp
│   ├── comms.cpp
│   └── tests/            # Standalone hardware unit tests & calibration tools
│       ├── test_oled.cpp
│       ├── test_ultrasonic.cpp
│       ├── test_loadcell.cpp
│       ├── test_ldr.cpp
│       ├── test_servos.cpp
│       └── test_prox_door.cpp
├── index.html            # Live bilingual (EN/BM) Firebase RTDB web dashboard
├── platformio.ini        # Multi-environment build config (main + 6 test envs)
└── .gitignore            # Excludes .pio/, IDE caches, and include/secrets.h
```

---

## Quick Start (Build & Hardware Calibration)

1. **Create Local Credentials:** Create `include/secrets.h` (ignored by Git) with your 2.4 GHz Wi-Fi SSID/password, Telegram Bot token/chat ID, and Firebase RTDB URL (no trailing slash).
2. **Run Individual Hardware Tests:** Select a test environment in PlatformIO (e.g., `test_oled`, `test_ultrasonic`, `test_ldr`, `test_loadcell`, `test_servos`, or `test_prox_door`) and open the Serial Monitor at **115200 baud**:
   ```bash
   pio run -e test_loadcell -t upload -t monitor
   ```
3. **Update Calibration Constants:** Copy your measured servo angles, `LDR_ITEM_THRESHOLD`, `BIN_HEIGHT_CM`, and `HX711_CAL_FACTOR` into `include/config.h` (and `src/main.cpp`).
4. **Flash Main Firmware:** Build and upload the default `[env:main]` environment:
   ```bash
   pio run -e main -t upload -t monitor
   ```