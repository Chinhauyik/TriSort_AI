#include <Arduino.h>
#include "config.h"

// Fallback in case config.h hasn't added LDR_ITEM_THRESHOLD yet
#ifndef LDR_ITEM_THRESHOLD
#define LDR_ITEM_THRESHOLD 3800
#endif

const int NUM_SAMPLES = 10;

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

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd.equalsIgnoreCase("r")) {
    minRaw = 4095;
    maxRaw = 0;
    Serial.println("[LDR] Min/Max range reset.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: LDR Inlet Sensor Test & Calibration ===");
  Serial.printf("Pin: GPIO %d (ADC1) | Configured LDR_ITEM_THRESHOLD: %d\n",
                PIN_LDR, LDR_ITEM_THRESHOLD);
  Serial.println("Type 'r' + Enter to reset Min/Max calibration tracker.\n");

  // Configure 12-bit resolution (0-4095) and full ~0-3.3V input range
  pinMode(PIN_LDR, INPUT);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
}

void loop() {
  handleSerialCommands();

  int   ldrRaw    = readAveragedLDR();
  float volts     = (ldrRaw / 4095.0f) * 3.3f;
  bool  triggered = (ldrRaw >= LDR_ITEM_THRESHOLD);

  if (ldrRaw < minRaw) minRaw = ldrRaw;
  if (ldrRaw > maxRaw) maxRaw = ldrRaw;

  Serial.printf("LDR (GPIO %d): %4d (%.2fV) | Status: %-13s | Min: %4d Max: %4d",
                PIN_LDR, ldrRaw, volts,
                triggered ? "ITEM DETECTED" : "CLEAR",
                minRaw, maxRaw);

  // Suggest midpoint threshold once both empty and blocked states have been seen
  if ((maxRaw - minRaw) >= 200) {
    int suggested = (minRaw + maxRaw) / 2;
    Serial.printf(" | Suggested Threshold: %d", suggested);
  }

  // PCB wiring fault hints
  if (ldrRaw <= 10) {
    Serial.print("  [WARN: ~0V - check R9 connected to 3V3]");
  } else if (ldrRaw >= 4090) {
    Serial.print("  [WARN: ~3.3V - check LDR connection/GND]");
  }

  Serial.println();
  delay(500);
}