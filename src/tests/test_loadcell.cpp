/**
 * @file test_loadcell.cpp
 * @brief Standalone test & calibration tool for the HX711 + 1kg load cell
 *        on PCB header H7 (Pin 1: +3.3V, Pin 2: DT/GPIO 14, Pin 3: SCK/GPIO 27, Pin 4: GND).
 */
#include <Arduino.h>
#include <math.h>
#include "HX711.h"
#include "config.h"

#ifndef ITEM_MAX_MASS_G
#define ITEM_MAX_MASS_G 1000.0f
#endif

HX711 scale;

const unsigned long POLL_INTERVAL_MS = 500;

// Start with your default factor (update once calibrated)
float calFactor    = 420.0f;
bool  hxReady      = false;
bool  paused       = false;
unsigned long lastPollMs = 0;

void printWiringHint() {
  Serial.printf("[HX711] Not found! Check PCB H7 -> Pin1:+3.3V | Pin2:DT (GPIO %d) | Pin3:SCK (GPIO %d) | Pin4:GND\n",
                PIN_HX711_DT, PIN_HX711_SCK);
}

void printHelp() {
  Serial.println("\n--- Serial Commands (115200 baud) ---");
  Serial.println("  t         -> Tare / zero the empty platform");
  Serial.println("  c <grams> -> Auto-calibrate with a known weight (e.g. 'c 100')");
  Serial.println("  r         -> Reset to raw mode (factor = 1.0)");
  Serial.println("  p         -> Pause / resume live readings");
  Serial.println("-------------------------------------\n");
}

void tryInitAndTare() {
  if (scale.wait_ready_timeout(2000)) {
    scale.set_scale(calFactor);
    scale.tare(10);
    hxReady = true;
    Serial.println("[HX711] Ready and tared. Place an item on the platform.");
  } else {
    hxReady = false;
    printWiringHint();
  }
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.equalsIgnoreCase("t")) {
    if (!scale.wait_ready_timeout(1000)) {
      Serial.println("[HX711] Cannot tare — sensor not ready.");
      return;
    }
    Serial.println("Taring... keep platform empty.");
    scale.tare(10);
    Serial.println("[HX711] Tare complete.");
  } else if (cmd.equalsIgnoreCase("r")) {
    calFactor = 1.0f;
    scale.set_scale(calFactor);
    Serial.println("[HX711] Reset to raw mode (calFactor = 1.0).");
  } else if (cmd.equalsIgnoreCase("p")) {
    paused = !paused;
    Serial.printf("[HX711] Live output %s.\n", paused ? "PAUSED" : "RESUMED");
  } else if (cmd.startsWith("c ") || cmd.startsWith("C ")) {
    float knownGrams = cmd.substring(2).toFloat();
    if (knownGrams <= 0.0f) {
      Serial.println("[ERROR] Enter a positive weight in grams, e.g.: c 100");
      return;
    }
    if (!scale.wait_ready_timeout(1000)) {
      Serial.println("[HX711] Sensor not ready — check H7 wiring.");
      return;
    }

    // get_value(10) returns raw offset-subtracted average (independent of current scale)
    double rawNet = scale.get_value(10);
    if (fabs(rawNet) < 10.0) {
      Serial.println("[ERROR] Reading too close to zero. Make sure weight is on the scale.");
      return;
    }

    calFactor = (float)(rawNet / knownGrams);
    scale.set_scale(calFactor);

    Serial.println("\n=== CALIBRATION COMPLETE ===");
    Serial.printf("Known Weight : %.1f g\n", knownGrams);
    Serial.printf("Raw Net Value: %.0f\n", rawNet);
    if (calFactor < 0.0f) {
      Serial.println("[NOTE] Negative factor works fine in code (load cell arrow/wiring inverted).");
    }
    Serial.printf("Paste into src/main.cpp:\n  const float HX711_CAL_FACTOR = %.2ff;\n", calFactor);
    Serial.println("============================\n");
  } else {
    printHelp();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: HX711 Load Cell Test & Calibration (PCB H7) ===");
  Serial.printf("PCB H7 Pinout -> Pin1:+3.3V | Pin2:DT (GPIO %d) | Pin3:SCK (GPIO %d) | Pin4:GND\n",
                PIN_HX711_DT, PIN_HX711_SCK);

  scale.begin(PIN_HX711_DT, PIN_HX711_SCK);
  Serial.println("Taring... keep the platform empty.");
  delay(500);
  tryInitAndTare();
  printHelp();
  lastPollMs = millis();
}

void loop() {
  handleSerialCommands();

  if (!paused && (millis() - lastPollMs >= POLL_INTERVAL_MS)) {
    lastPollMs = millis();

    if (scale.wait_ready_timeout(200)) {
      if (!hxReady) {
        // Automatically recover if wiring was plugged in after boot
        tryInitAndTare();
      }
      double rawNet = scale.get_value(5);
      float  grams  = (float)(rawNet / calFactor);

      Serial.printf("Raw Net: %8.0f | Mass: %7.1f g | Factor: %.2f%s\n",
                    rawNet, grams, calFactor,
                    (grams > ITEM_MAX_MASS_G) ? "  [OVERLOAD > 1kg!]" : "");
    } else {
      hxReady = false;
      printWiringHint();
    }
  }

  delay(20);
}