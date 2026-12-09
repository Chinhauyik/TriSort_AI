/**
 * @file test_ldr.cpp
 * @brief Standalone test & calibration tool for the 3-pin LDR module on PCB header H9 (GPIO 15).
 *        Defaults to Digital (DO) mode because GPIO 15 is on ADC2 (incompatible with analogRead while Wi-Fi is on).
 */
#include <Arduino.h>
#include "config.h"

#ifndef LDR_ACTIVE_STATE
#define LDR_ACTIVE_STATE HIGH
#endif

#ifndef LDR_ITEM_THRESHOLD
#define LDR_ITEM_THRESHOLD 3800
#endif

const int NUM_SAMPLES = 10;
const unsigned long PRINT_INTERVAL_MS = 500;

bool digitalMode   = true;              // Default: Digital DO mode (Wi-Fi safe for main.cpp)
int  activeState   = LDR_ACTIVE_STATE;  // HIGH or LOW when item blocks light
bool lastTriggered = false;
unsigned long detectCount   = 0;
unsigned long lastPrintTime = 0;

// Analog bench-diagnostic tracker
int minRaw = 4095;
int maxRaw = 0;

int readAveragedLDR() {
  long sum = 0;
  for (int i = 0; i < NUM_SAMPLES; i++) {
    sum += analogRead(PIN_LDR);
    delay(5);
  }
  return (int)(sum / NUM_SAMPLES);
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  d -> Digital DO mode [DEFAULT - required for Wi-Fi in main.cpp]");
  Serial.println("  a -> Analog AO mode  [Bench check only - ADC2 disabled when Wi-Fi is on]");
  Serial.println("  f -> Flip digital active polarity (HIGH <-> LOW)");
  Serial.println("  r -> Reset detection count / analog Min-Max tracker\n");
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.equalsIgnoreCase("d")) {
    digitalMode = true;
    pinMode(PIN_LDR, INPUT);
    Serial.println("[LDR] Switched to DIGITAL (DO) mode (Wi-Fi safe).");
  } else if (cmd.equalsIgnoreCase("a")) {
    digitalMode = false;
    pinMode(PIN_LDR, INPUT);
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    Serial.println("[LDR] Switched to ANALOG (AO) mode (bench diagnostic only - no Wi-Fi).");
  } else if (cmd.equalsIgnoreCase("f")) {
    activeState = (activeState == HIGH) ? LOW : HIGH;
    Serial.printf("[LDR] Active trigger polarity set to %s (update LDR_ACTIVE_STATE in config.h if changed).\n",
                  (activeState == HIGH) ? "HIGH" : "LOW");
  } else if (cmd.equalsIgnoreCase("r")) {
    detectCount = 0;
    minRaw = 4095;
    maxRaw = 0;
    Serial.println("[LDR] Counters and Min/Max range reset.");
  } else {
    printHelp();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: LDR Module Test & Calibration (PCB H9) ===");
  Serial.printf("Pin: GPIO %d (ADC2) | Mode: DIGITAL (DO) | Active State: %s\n",
                PIN_LDR, (activeState == HIGH) ? "HIGH" : "LOW");
  printHelp();

  pinMode(PIN_LDR, INPUT);
  lastTriggered = (digitalRead(PIN_LDR) == activeState);
  lastPrintTime = millis();
}

void loop() {
  handleSerialCommands();

  unsigned long now = millis();

  if (digitalMode) {
    int  rawState  = digitalRead(PIN_LDR);
    bool triggered = (rawState == activeState);
    bool changed   = (triggered != lastTriggered);

    if (changed) {
      if (triggered) detectCount++;
      lastTriggered = triggered;
    }

    if (changed || (now - lastPrintTime >= PRINT_INTERVAL_MS)) {
      lastPrintTime = now;
      Serial.printf("[DO] GPIO %d = %-4s | Status: %-13s | Triggers: %lu%s\n",
                    PIN_LDR,
                    (rawState == HIGH) ? "HIGH" : "LOW",
                    triggered ? "ITEM DETECTED" : "CLEAR",
                    detectCount,
                    changed ? "  <-- STATE CHANGED" : "");
    }

    delay(50);
  } else {
    if (now - lastPrintTime >= PRINT_INTERVAL_MS) {
      lastPrintTime = now;

      int   ldrRaw    = readAveragedLDR();
      float volts     = (ldrRaw / 4095.0f) * 3.3f;
      bool  triggered = (ldrRaw >= LDR_ITEM_THRESHOLD);

      if (ldrRaw < minRaw) minRaw = ldrRaw;
      if (ldrRaw > maxRaw) maxRaw = ldrRaw;

      Serial.printf("[AO] GPIO %d: %4d (%.2fV) | Status: %-13s | Min: %4d Max: %4d",
                    PIN_LDR, ldrRaw, volts,
                    triggered ? "ITEM DETECTED" : "CLEAR",
                    minRaw, maxRaw);

      if ((maxRaw - minRaw) >= 200) {
        Serial.printf(" | Suggested: %d", (minRaw + maxRaw) / 2);
      }

      if (ldrRaw <= 10 || ldrRaw >= 4090) {
        Serial.print("  [HINT: Rail reading - verify AO vs DO pin on H9]");
      }

      Serial.println();
    }

    delay(20);
  }
}