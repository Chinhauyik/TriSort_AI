/**
 * @file main.cpp
 * @brief Main firmware for TriSort AI peripheral controller (OLED UI, 3x HC-SR04 sensors,
 *        door safety interlock on PCB J5, buzzer feedback on PCB J4, Telegram alerts,
 *        and Firebase RTDB telemetry).
 */
#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "comms.h"
#include "oled_ui.h"
#include "ultrasonic.h"

// ============================================================================
// THRESHOLDS & TIMING CONSTANTS
// ============================================================================
#define BIN_RESET_PERCENT  70      // Hysteresis level (%) to re-arm Telegram "Bin Full" alert
#define BIN_EMPTY_PERCENT  15      // Fill level (%) considered emptied after servicing

const int DOOR_OPEN_STATE = HIGH;  // INPUT_PULLUP reads HIGH when door opens (flip to LOW if NC)

const unsigned long SENSOR_INTERVAL_MS = 1000;   // Read 3x HC-SR04 every 1 second
const unsigned long SYNC_INTERVAL_MS   = 10000;  // Periodic Firebase RTDB sync every 10 seconds

// ============================================================================
// GLOBAL TELEMETRY & STATE VARIABLES
// ============================================================================
int   bin1Pct  = 0,    bin2Pct  = 0,    bin3Pct  = 0;     // Current fill levels (0-100%)
float massBin1 = 0.0f, massBin2 = 0.0f, massBin3 = 0.0f;  // Cumulative mass per bin (kg)
int   totalSorted = 0;                                    // Successfully sorted items
int   wetRejected = 0;                                    // Wet/liquid rejected items

bool doorOpen     = false;  // Current service door interlock state
bool lastDoorOpen = false;  // Previous debounced state for edge detection

// Hysteresis flags so Telegram alerts fire once per fill cycle
bool alertSent1 = false, alertSent2 = false, alertSent3 = false;

unsigned long lastSensorTime = 0;
unsigned long lastSyncTime   = 0;

/**
 * @brief Pulses the feedback buzzer on PCB J4 (GPIO 19).
 *        Note: If using a passive buzzer instead of an active buzzer, replace
 *        digitalWrite() with tone(PIN_BUZZER, 2000, durationMs).
 */
void buzzFeedback(unsigned long durationMs) {
#ifdef PIN_BUZZER
  digitalWrite(PIN_BUZZER, HIGH);
  delay(durationMs);
  digitalWrite(PIN_BUZZER, LOW);
#else
  (void)durationMs;
#endif
}

/**
 * @brief Checks all 3 bins against BIN_FULL_PERCENT (85%) or BIN_MAX_MASS_KG (5.0 kg)
 *        and sends Telegram alerts once per fill cycle.
 */
void checkBinAlerts() {
  // Bin 1: Paper
  if ((bin1Pct >= BIN_FULL_PERCENT || massBin1 >= BIN_MAX_MASS_KG) && !alertSent1) {
    sendTelegramAlert("TriSort AI Alert: Paper Bin is FULL (" + String(bin1Pct) + "%, " + String(massBin1, 2) + " kg)");
    alertSent1 = true;
  } else if (bin1Pct < BIN_RESET_PERCENT && massBin1 < BIN_MAX_MASS_KG) {
    alertSent1 = false;
  }

  // Bin 2: Glass
  if ((bin2Pct >= BIN_FULL_PERCENT || massBin2 >= BIN_MAX_MASS_KG) && !alertSent2) {
    sendTelegramAlert("TriSort AI Alert: Glass Bin is FULL (" + String(bin2Pct) + "%, " + String(massBin2, 2) + " kg)");
    alertSent2 = true;
  } else if (bin2Pct < BIN_RESET_PERCENT && massBin2 < BIN_MAX_MASS_KG) {
    alertSent2 = false;
  }

  // Bin 3: Plastic & Aluminium
  if ((bin3Pct >= BIN_FULL_PERCENT || massBin3 >= BIN_MAX_MASS_KG) && !alertSent3) {
    sendTelegramAlert("TriSort AI Alert: Plastic/Alu Bin is FULL (" + String(bin3Pct) + "%, " + String(massBin3, 2) + " kg)");
    alertSent3 = true;
  } else if (bin3Pct < BIN_RESET_PERCENT && massBin3 < BIN_MAX_MASS_KG) {
    alertSent3 = false;
  }
}

/**
 * @brief Refreshes the 0.91" (128x32) OLED display based on door safety state.
 */
void updateOLED() {
  if (doorOpen) {
    showStatusScreen("!! SYSTEM PAUSED !!", "Service Door Open", "Close door to resume");
  } else {
    showBinLevels(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected);
  }
}

/**
 * @brief Reads all 3 ultrasonic sensors and updates global bin fill percentages.
 * @return Raw BinLevels struct for diagnostics or post-service checks.
 */
BinLevels pollUltrasonicBins() {
  BinLevels bins = readAllBins();
  bin1Pct = bins.paperPct;
  bin2Pct = bins.glassPct;
  bin3Pct = bins.plasticPct;

  Serial.printf("[BINS] Paper: %s (%d%%) | Glass: %s (%d%%) | Plastic: %s (%d%%)\n",
                (bins.paperCm   < 0.0f) ? "ERR" : String(bins.paperCm,   1).c_str(), bin1Pct,
                (bins.glassCm   < 0.0f) ? "ERR" : String(bins.glassCm,   1).c_str(), bin2Pct,
                (bins.plasticCm < 0.0f) ? "ERR" : String(bins.plasticCm, 1).c_str(), bin3Pct);
  return bins;
}

/**
 * @brief Automatically resets cumulative mass for any bin emptied while the service door was open.
 */
void checkEmptiedBinsAfterService() {
  BinLevels bins = pollUltrasonicBins();

  if (bins.paperCm >= 0.0f && bin1Pct <= BIN_EMPTY_PERCENT && massBin1 > 0.0f) {
    massBin1   = 0.0f;
    alertSent1 = false;
    Serial.println("[SERVICE] Paper bin emptied -> cumulative mass reset to 0.00 kg.");
  }
  if (bins.glassCm >= 0.0f && bin2Pct <= BIN_EMPTY_PERCENT && massBin2 > 0.0f) {
    massBin2   = 0.0f;
    alertSent2 = false;
    Serial.println("[SERVICE] Glass bin emptied -> cumulative mass reset to 0.00 kg.");
  }
  if (bins.plasticCm >= 0.0f && bin3Pct <= BIN_EMPTY_PERCENT && massBin3 > 0.0f) {
    massBin3   = 0.0f;
    alertSent3 = false;
    Serial.println("[SERVICE] Plastic/Alu bin emptied -> cumulative mass reset to 0.00 kg.");
  }
}

/**
 * @brief Updates cumulative mass and item counters after each sorting cycle, then syncs immediately.
 * @param binIndex      1 = Paper, 2 = Glass, 3 = Plastic/Alu, 0 = Rejected (Wet/Liquid).
 * @param itemMassGrams Item weight measured by HX711 load cell in grams.
 */
void recordDrop(int binIndex, float itemMassGrams) {
  if (isnan(itemMassGrams) || isinf(itemMassGrams) || itemMassGrams < 0.0f) {
    itemMassGrams = 0.0f;
  }

  float massKg = itemMassGrams / 1000.0f;

  if (binIndex == 1) {
    massBin1 += massKg;
    totalSorted++;
    buzzFeedback(BUZZ_OK_MS);
  } else if (binIndex == 2) {
    massBin2 += massKg;
    totalSorted++;
    buzzFeedback(BUZZ_OK_MS);
  } else if (binIndex == 3) {
    massBin3 += massKg;
    totalSorted++;
    buzzFeedback(BUZZ_OK_MS);
  } else {
    wetRejected++;
    buzzFeedback(BUZZ_REJECT_MS);
  }

  if (!doorOpen) {
    checkBinAlerts();
  }
  updateOLED();
  updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
  lastSyncTime = millis();
}

/**
 * @brief Bench-testing Serial commands (115200 baud) to simulate drops and verify cloud/OLED sync.
 *        Commands: "d <0-3> <grams>" (e.g. "d 1 45"), "s" (force sync), "r" (reset counters & masses)
 */
void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.startsWith("d ") || cmd.startsWith("D ")) {
    int binIdx = 0;
    float grams = 0.0f;
    if (sscanf(cmd.c_str() + 2, "%d %f", &binIdx, &grams) == 2 && binIdx >= 0 && binIdx <= 3) {
      Serial.printf("[SIM] Recording drop -> Bin %d, %.1f g\n", binIdx, grams);
      recordDrop(binIdx, grams);
    } else {
      Serial.println("[SIM] Usage: d <0=Wet, 1=Paper, 2=Glass, 3=Plastic> <grams>");
    }
  } else if (cmd.equalsIgnoreCase("s")) {
    Serial.println("[SIM] Forcing sensor poll & Firebase sync...");
    pollUltrasonicBins();
    if (!doorOpen) {
      checkBinAlerts();
    }
    updateOLED();
    updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
    lastSensorTime = millis();
    lastSyncTime   = millis();
  } else if (cmd.equalsIgnoreCase("r")) {
    massBin1 = massBin2 = massBin3 = 0.0f;
    totalSorted = wetRejected = 0;
    alertSent1 = alertSent2 = alertSent3 = false;
    Serial.println("[SIM] Reset all masses, counters, and alert flags.");
    updateOLED();
    updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
    lastSyncTime = millis();
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n=== TriSort AI Peripheral Controller Booting ===");
  Serial.printf("[PCB] US1(H4):%d/%d | US2(H5):%d/%d | US3(H6):%d/%d | DOOR(J5):%d | BUZZ(J4):%d\n",
                PIN_US_PAPER_TRIG, PIN_US_PAPER_ECHO,
                PIN_US_GLASS_TRIG, PIN_US_GLASS_ECHO,
                PIN_US_PLASTIC_TRIG, PIN_US_PLASTIC_ECHO,
                PIN_DOOR_SW, PIN_BUZZER);

  // Initialize buzzer OFF immediately to prevent startup noise
#ifdef PIN_BUZZER
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
#endif

  // Configure safety interlock limit switch (PCB J5) with internal pull-up resistor
  pinMode(PIN_DOOR_SW, INPUT_PULLUP);
  doorOpen     = (digitalRead(PIN_DOOR_SW) == DOOR_OPEN_STATE);
  lastDoorOpen = doorOpen;

  // Initialize hardware peripherals with immediate OLED feedback
  initUltrasonic();
  initOLED();
  showStatusScreen("TriSort AI", "Booting...", "Connecting Wi-Fi...");

  initWiFi();

  // Take initial bin reading and push startup state to OLED & Firebase
  pollUltrasonicBins();
  if (!doorOpen) {
    checkBinAlerts();
  }
  updateOLED();
  updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);

  lastSensorTime = millis();
  lastSyncTime   = millis();
  Serial.println("[BOOT] Ready. Serial test cmds: 'd <0-3> <grams>' | 's' | 'r'");
}

void loop() {
  handleSerialCommands();

  // 1. Poll service door safety interlock (PCB J5) with 30ms debounce
  bool rawDoorOpen = (digitalRead(PIN_DOOR_SW) == DOOR_OPEN_STATE);
  if (rawDoorOpen != lastDoorOpen) {
    delay(30);
    rawDoorOpen = (digitalRead(PIN_DOOR_SW) == DOOR_OPEN_STATE);

    if (rawDoorOpen != lastDoorOpen) {
      bool wasOpen = lastDoorOpen;
      doorOpen     = rawDoorOpen;
      lastDoorOpen = doorOpen;

      Serial.printf("[DOOR] Service door %s\n", doorOpen ? "OPENED (Paused)" : "CLOSED (Resumed)");

      // If door just closed after servicing, auto-reset mass for any emptied bins
      if (wasOpen && !doorOpen) {
        checkEmptiedBinsAfterService();
        checkBinAlerts();
      }

      updateOLED();
      updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
      lastSensorTime = millis();
      lastSyncTime   = millis();
    }
  }

  unsigned long now = millis();

  // 2. Periodically measure ultrasonic levels, check alerts (only when door closed), and refresh OLED (every 1s)
  if (now - lastSensorTime >= SENSOR_INTERVAL_MS) {
    lastSensorTime = now;
    pollUltrasonicBins();
    if (!doorOpen) {
      checkBinAlerts();
    }
    updateOLED();
  }

  // 3. Periodic Firebase RTDB telemetry sync (every 10s)
  if (now - lastSyncTime >= SYNC_INTERVAL_MS) {
    lastSyncTime = now;
    updateFirebase(bin1Pct, bin2Pct, bin3Pct, massBin1, massBin2, massBin3, totalSorted, wetRejected, doorOpen);
  }

  delay(20);
}