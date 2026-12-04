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
* **Edge Vision Classification:** Runs an `int8`-quantized MobileNet model (96×96 input, trained via Edge Impulse) directly on an **ESP32-CAM** with zero cloud latency and full student privacy (no images uploaded).
* **Probabilistic Sensor Fusion & 3-Sigma Mass Veto:** Combines camera inference, inductive metal detection, optical LDR presence, and HX711 load-cell mass:
  $$P(\text{Class}) = w_{\text{cam}}P_{\text{cam}} + w_{\text{ind}}P_{\text{ind}} + w_{\text{mass}}P_{\text{mass}} + w_{\text{opt}}P_{\text{opt}}$$
  Items exceeding a 3-sigma mass deviation from their expected empty weight are automatically flagged as liquid-contaminated and rejected.
* **Single-Inlet Mechanical Routing:** Central V-groove drop shelf mounted on a 1kg load cell paired with dual 3D-printed PLA diverter flaps actuated by high-torque **MG996R** servos on **608ZZ** bearings.
* **IoT Telemetry & Automated Alerts:** Three **HC-SR04** ultrasonic sensors monitor bin fill levels, updating an **Adafruit IO** dashboard and sending automated **Telegram Bot** alerts to cleaning staff at **≥ 85% capacity**.
* **Hardware Safety Interlocks:** Dual cabinet door micro-limit switches wired in series cut actuator power immediately whenever maintenance doors are opened.

---

## Performance Targets
* **Overall Sorting Accuracy:** > 90% (validated across 150 edge-case test drops via confusion matrix, Precision, Recall, and F1-score)
* **Liquid/Contamination Rejection Rate:** > 95%
* **Bin Full Alert Threshold:** 85% capacity

---

## Hardware Pin Configuration (NodeMCU ESP32)

| Component | Pin / Signal | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **SSD1306 OLED (0.96" I2C)** | SDA / SCL | `21` / `22` | 3.3V logic |
| **HX711 + 1kg Load Cell** | DT / SCK | `18` / `19` | 3.3V logic |
| **Ultrasonic — Paper (Blue)** | TRIG / ECHO | `25` / `35` | 1kΩ/2kΩ divider on ECHO |
| **Ultrasonic — Glass (Brown)** | TRIG / ECHO | `26` / `36` | 1kΩ/2kΩ divider on ECHO |
| **Ultrasonic — Plastic (Orange)** | TRIG / ECHO | `33` / `39` | 1kΩ/2kΩ divider on ECHO |
| **Diverter Servo 1 (MG996R)** | PWM | `13` | External 5V + Common GND |
| **Trapdoor Servo (MG996R)** | PWM | `14` | External 5V + Common GND |
| **Diverter Servo 2 (MG996R)** | PWM | `32` | External 5V + Common GND |
| **Optical LDR Sensor** | Analog Out | `34` | Input-only ADC |
| **Inductive Proximity (M12)** | Signal Out | `27` | Step down to 3.3V |
| **ESP32-CAM (UART2)** | RX2 / TX2 | `16` / `17` | Cross-connect TX/RX |
| **Buzzer** | Signal | `23` | Audio feedback |
| **Door Safety Limit Switches** | Sense | `4` | `INPUT_PULLUP` + series motor power cut |

---

## Project Structure (PlatformIO)
```text
TriSort_AI/
├── include/
│   ├── config.h          # GPIO pin definitions & bin calibration thresholds
│   ├── secrets.h         # Wi-Fi, Adafruit IO & Telegram credentials (gitignored)
│   ├── oled_ui.h         # SSD1306 OLED UI declarations
│   ├── ultrasonic.h      # HC-SR04 fill-level sensing declarations
│   └── comms.h           # Telegram Bot & IoT telemetry declarations
├── src/
│   ├── main.cpp          # Main state machine & sensor fusion loop
│   ├── oled_ui.cpp
│   ├── ultrasonic.cpp
│   ├── comms.cpp
│   └── tests/            # Standalone hardware unit tests
│       ├── test_oled.cpp
│       ├── test_ultrasonic.cpp
│       ├── test_loadcell.cpp
│       ├── test_ldr.cpp
│       ├── test_servos.cpp
│       └── test_prox_door.cpp
├── platformio.ini        # Multi-environment build config (main + 6 test envs)
└── .gitignore            # Excludes .pio/ and include/secrets.h