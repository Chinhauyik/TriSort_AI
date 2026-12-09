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

## Hardware Pin Configuration (ESP32 DOIT DevKit V1 — Custom PCB)

| Component | PCB Header | Pin / Signal | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **SSD1306 OLED (0.91" I2C, 128×32)** | `H8` (`OLED_091`) | SDA / SCL | `21` / `22` | 3.3V logic, I2C addr `0x3C` (Pin 1: GND, 2: +3.3V, 3: SCL, 4: SDA) |
| **HX711 + 1 kg Load Cell** | `H7` (`HX711`) | DT / SCK | `14` / `27` | 3.3V logic (Pin 1: +3.3V, 2: DT, 3: SCK, 4: GND) |
| **Ultrasonic — Paper (Blue)** | `H4` (`US_1`) | TRIG / ECHO | `26` / `35` | 5V logic; `R1` (`2kΩ`) on ECHO (input-only GPIO) |
| **Ultrasonic — Glass (Brown)** | `H5` (`US_2`) | TRIG / ECHO | `25` / `34` | 5V logic; `R2` (`2kΩ`) on ECHO (input-only GPIO) |
| **Ultrasonic — Plastic (Orange)** | `H6` (`US_3`) | TRIG / ECHO | `33` / `39` | 5V logic; `R3` (`2kΩ`) on ECHO (input-only GPIO) |
| **Diverter Servo 1 (MG996R)** | `H1` (`SERVO_1`) | PWM1 | `4` | `6V_SERVO` rail (`J1` + `C1` `1000µF`) + Common GND |
| **Trapdoor Servo (MG996R)** | `H2` (`SERVO_2`) | PWM2 | `5` | `6V_SERVO` rail (`J1`) + Common GND |
| **Diverter Servo 2 (MG996R)** | `H3` (`SERVO_3`) | PWM3 | `18` | `6V_SERVO` rail (`J1`) + Common GND |
| **Optical LDR Module** | `H9` (`LDR_MOD`) | Digital Out (`DO`) | `15` | 3.3V logic; ADC2 pin — use Digital `DO` mode (Wi-Fi safe) |
| **Inductive Proximity (M12)** | `J7` (`M12_INDUCTIVE`) | Signal (`BLACK`) | `32` | `INPUT_PULLUP` (**NPN open-collector only**; 12V via `J3`) |
| **ESP32-CAM (UART2)** | `U2` (`ESP32-CAM`) | RX2 / TX2 | `16` / `17` | 115200 baud, cross-connect `U0T`/`U0R`; `5V_LOGIC` |
| **Buzzer** | `J4` (`BTN_PAPER`) | Signal | `19` | Repurposed 2-pin terminal; audio feedback (`OK` / `REJECT`) |
| **Door Safety Limit Switches** | `J5` (`BTN_GLASS`) | Sense | `23` | Repurposed 2-pin terminal; `INPUT_PULLUP` + series motor power cut |
| **Spare Terminal** | `J6` (`BTN_PLASTIC`) | Spare I/O | `13` | Unused 2-pin terminal (`GPIO 13` + `GND`) |
| **Power Supply Inputs** | `J1` / `J2` / `J3` | `6V` / `5V` / `12V` | — | `J1`: Servo 6V (`C1` `1000µF`), `J2`: Logic 5V, `J3`: M12 Sensor 12V |

> **PCB Assembly Notes:**
> - **LDR Module (`H9`):** Connect the module's **`DO`** output (not `AO`) and tune its onboard potentiometer so `digitalRead(15)` works reliably while Wi-Fi is active.
> - **Ultrasonic Echo Protection (`R1`–`R3`):** The PCB routes `2kΩ` series resistors on `ECHO1`–`ECHO3`; adding an optional `3.3kΩ` pull-down resistor to `GND` on GPIOs `35`, `34`, and `39` clamps 5V echo pulses strictly below 3.3V.
> - **M12 Inductive Sensor (`J7`):** Verify the sensor is an **NPN** model before powering `J3` (`12V_IN`) so 12V is never driven into `GPIO 32`.

---

## Project Structure (PlatformIO)
```text
TriSort_AI/
├── include/
│   ├── config.h          # PCB GPIO pin definitions, servo angles & bin thresholds
│   ├── secrets.h         # Wi-Fi, Telegram Bot & Firebase RTDB credentials (gitignored)
│   ├── oled_ui.h         # 0.91" (128x32) SSD1306 OLED UI declarations
│   ├── ultrasonic.h      # HC-SR04 fill-level sensing declarations
│   └── comms.h           # Wi-Fi, Telegram Bot & Firebase RTDB declarations
├── src/
│   ├── main.cpp          # Main firmware controller, buzzer & telemetry loop
│   ├── oled_ui.cpp
│   ├── ultrasonic.cpp
│   ├── comms.cpp
│   └── tests/            # Standalone PCB hardware unit tests & calibration tools
│       ├── test_oled.cpp
│       ├── test_ultrasonic.cpp
│       ├── test_loadcell.cpp
│       ├── test_ldr.cpp
│       ├── test_servos.cpp
│       └── test_prox_door.cpp
├── index.html            # Live bilingual (EN/BM) Firebase RTDB web dashboard
├── .nojekyll             # Serves static GitHub Pages dashboard without Jekyll processing
├── platformio.ini        # Multi-environment build config (huge_app.csv, main + 6 test envs)
└── .gitignore            # Excludes .pio/, IDE caches, and include/secrets.h
```

---

## Quick Start (Build & Hardware Calibration)

1. **Create Local Credentials:** Create `include/secrets.h` (ignored by Git) with your 2.4 GHz Wi-Fi SSID/password, Telegram Bot token/chat ID, and Firebase RTDB URL (no trailing slash).
2. **Run Individual PCB Hardware Tests:** Select a test environment in PlatformIO (`test_oled`, `test_ultrasonic`, `test_ldr`, `test_loadcell`, `test_servos`, or `test_prox_door`) and open the Serial Monitor at **115200 baud**:
   ```bash
   pio run -e test_loadcell -t upload -t monitor
   ```
3. **Update Calibration Constants:**
   - Measure empty bin depth using `c` in `test_ultrasonic` and update `BIN_HEIGHT_CM` in `include/config.h`.
   - Tune the LDR module's onboard potentiometer in Digital `DO` mode using `test_ldr` and confirm `LDR_ACTIVE_STATE` (`HIGH`/`LOW`) in `include/config.h`.
   - Tune MG996R servo endpoints using `test_servos` and copy your calibrated `HX711_CAL_FACTOR` from `test_loadcell`.
4. **Flash Main Firmware:** Build and upload the default `[env:main]` environment (configured with `huge_app.csv` in `platformio.ini` for ample TLS + Phase 2 Flash headroom):
   ```bash
   pio run -e main -t upload -t monitor
   ```