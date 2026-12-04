/**
 * @file main.cpp
 * @brief Main firmware for TriSort AI peripheral controller (OLED UI, HC-SR04 sensors,
 *        door safety interlock, Telegram alerts, and Firebase RTDB telemetry).
 */
#include <Arduino.h>
#include "config.h"
#include "comms.h"
#include "oled_ui.h"
#include "ultrasonic.h"

// Hysteresis threshold to re-arm Telegram alerts after a bin is emptied
#define BIN_RESET_PERCENT 70

// ============================================================================
// GLOBAL TELEMETRY & STATE VARIABLES
// ============================================================================
int bin1Pct = 0, bin2Pct = 0, bin3Pct = 0;               // Current fill levels (0-100%)
float massBin1 = 0.0f, massBin2 = 0.0f, massBin3 = 0.0f; // Cumulative mass per bin (kg)
int totalSorted = 0;                                     // Total successfully sorted items
int wetRejected = 0;                                     // Total liquid/contaminated items rejected

bool doorOpen = false;                                   // Current service door interlock state
bool lastDoorOpen = false;                               // Previous state for edge-change detection

// Hysteresis flags to ensure Telegram alerts are sent only once per full cycle
bool alertSent1 = false, alertSent2 = false, alertSent3 = false;

// Non-blocking timer for periodic Firebase cloud synchronization
unsigned long lastSyncTime = 0;
const unsigned long SYNC_INTERVAL_MS = 10000;            // Push telemetry every 10 seconds

/**
 * @brief Checks all 3 bins against BIN_FULL_PERCENT (85%) or BIN_MAX_MASS_KG (5.0 kg)
 *        and sends Telegram alerts once per fill cycle.
 */
void checkBinAlerts() {
  // Bin 1: Paper
  if ((bin1Pct >= BIN_FULL_PERCENT || massBin1 >= BIN_MAX_MASS_KG) && !alertSent1) {
    sendTelegramAlert("TriSort AI Alert: Paper Bin is FULL (" + String(bin1Pct) + "%, " + String(massBin1, 2) + "kg)");
    alertSent1 = true;
  } else if (bin1Pct < BIN_RESET_PERCENT && massBin1 < BIN_MAX_MASS_KG) {
    alertSent1 = false;
  }

  // Bin 2: Glass
  if ((bin2Pct >= BIN_FULL_PERCENT || massBin2 >= BIN_MAX_MASS_KG) && !alertSent2) {
    sendTelegramAlert("TriSort AI Alert: Glass Bin is FULL (" + String(bin2Pct) + "%, " + String(massBin2, 2) + "kg)");
    alertSent2 = true;
  } else if (bin2Pct < BIN_RESET_PERCENT && massBin2 < BIN_MAX_MASS_KG) {
    alertSent2 = false;
  }

  // Bin 3: Plastic & Aluminium
  if ((bin3Pct >= BIN_FULL_PERCENT || massBin3 >= BIN_MAX_MASS_KG) && !alertSent3) {
    sendTelegramAlert("TriSort AI Alert: Plastic/Alu Bin is FULL (" + String(bin3Pct) + "%, " + String(massBin3, 2) + "kg)");
    alertSent3 = true;
  } else if (bin3Pct < BIN_RESET_PERCENT && massBin3 < BIN_MAX_MASS_KG) {
    alertSent3 = false;
  }
}

/**
 * @brief Refreshes the OLED display via oled_ui.h based on door safety state.
 */
void updateOLED() {
  if (doorOpen) {
    showStatusScreen("!! SYSTEM PAUSED !!", "Service Door Open", "Close door to resume");
  } else {
    showBinLevels(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected);
  }
}

/**
 * @brief Updates cumulative mass and item counters after each sorting cycle, then syncs immediately.
 * @param binIndex      1 = Paper, 2 = Glass, 3 = Plastic/Alu, 0 = Rejected (Wet/Liquid).
 * @param itemMassGrams Item weight measured by HX711 load cell in grams.
 */
void recordDrop(int binIndex, float itemMassGrams) {
  if (binIndex == 1) {
    massBin1 += (itemMassGrams / 1000.0f);
    totalSorted++;
  } else if (binIndex == 2) {
    massBin2 += (itemMassGrams / 1000.0f);
    totalSorted++;
  } else if (binIndex == 3) {
    massBin3 += (itemMassGrams / 1000.0f);
    totalSorted++;
  } else {
    wetRejected++;
  }

  updateOLED();
  updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
}

void setup() {
  Serial.begin(115200);

  // Configure safety interlock limit switch with internal pull-up resistor
  pinMode(PIN_DOOR_SW, INPUT_PULLUP);

  // Initialize ultrasonic sensors, OLED display, Wi-Fi, and initial status screen
  initUltrasonic();
  initOLED();
  initWiFi();
  updateOLED();
}

void loop() {
  // 1. Poll service door safety interlock; push instant Firebase update on state change
  doorOpen = (digitalRead(PIN_DOOR_SW) == HIGH); // Flip to LOW if wired Normally Closed
  if (doorOpen != lastDoorOpen) {
    lastDoorOpen = doorOpen;
    updateOLED();
    updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
  }

  // 2. Measure current fill percentages for all three bins via ultrasonic.h
  BinLevels bins = readAllBins();
  bin1Pct = bins.paperPct;
  bin2Pct = bins.glassPct;
  bin3Pct = bins.plasticPct;

  Serial.printf("Raw Dist (cm) -> Paper: %.1f (%d%%), Glass: %.1f (%d%%), Plastic: %.1f (%d%%)\n",
                bins.paperCm, bin1Pct, bins.glassCm, bin2Pct, bins.plasticCm, bin3Pct);

  // 3. Trigger Telegram notifications if any bin hits >= 85% or >= 5.0 kg
  checkBinAlerts();

  // 4. Refresh local OLED and sync telemetry to Firebase every 10 seconds
  updateOLED();
  if (millis() - lastSyncTime >= SYNC_INTERVAL_MS) {
    lastSyncTime = millis();
    updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
  }

  delay(100);
}