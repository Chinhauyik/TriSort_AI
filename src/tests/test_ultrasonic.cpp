/**
 * @file test_ultrasonic.cpp
 * @brief Standalone test & empty-height calibration tool for 3x HC-SR04 sensors
 *        on PCB headers H4 (US_1), H5 (US_2), and H6 (US_3).
 */
#include <Arduino.h>
#include "config.h"
#include "ultrasonic.h"

const unsigned long POLL_INTERVAL_MS = 1000;
const int CAL_SAMPLES = 5;

bool paused = false;
unsigned long lastPollMs = 0;

void formatBinReading(char* buf, size_t len, const char* label, float cm, int pct) {
  if (cm < 0.0f) {
    snprintf(buf, len, "%s:  ERR  (---%%)", label);
  } else {
    snprintf(buf, len, "%s: %5.1f cm (%3d%%%s)",
             label, cm, pct, (pct >= BIN_FULL_PERCENT) ? " FULL!" : "");
  }
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  c -> Measure empty bin height (averages 5 readings for BIN_HEIGHT_CM)");
  Serial.println("  p -> Pause / resume live 1-second output\n");
}

void measureEmptyBinHeight() {
  Serial.println("\n[CAL] Measuring empty bin depth (ensure all 3 bins are empty)...");

  float sumPaper = 0.0f, sumGlass = 0.0f, sumPlastic = 0.0f;
  int   cntPaper = 0,    cntGlass = 0,    cntPlastic = 0;

  for (int i = 0; i < CAL_SAMPLES; i++) {
    BinLevels bins = readAllBins();
    if (bins.paperCm   >= 0.0f) { sumPaper   += bins.paperCm;   cntPaper++;   }
    if (bins.glassCm   >= 0.0f) { sumGlass   += bins.glassCm;   cntGlass++;   }
    if (bins.plasticCm >= 0.0f) { sumPlastic += bins.plasticCm; cntPlastic++; }
    delay(200);
  }

  Serial.println("[CAL] Suggested BIN_HEIGHT_CM measurements:");
  Serial.printf("  Paper   (H4 / US_1): %s\n",
                (cntPaper   > 0) ? (String(sumPaper   / cntPaper,   1) + " cm").c_str() : "ERR (check wiring/R1)");
  Serial.printf("  Glass   (H5 / US_2): %s\n",
                (cntGlass   > 0) ? (String(sumGlass   / cntGlass,   1) + " cm").c_str() : "ERR (check wiring/R2)");
  Serial.printf("  Plastic (H6 / US_3): %s\n\n",
                (cntPlastic > 0) ? (String(sumPlastic / cntPlastic, 1) + " cm").c_str() : "ERR (check wiring/R3)");
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.equalsIgnoreCase("c")) {
    measureEmptyBinHeight();
    lastPollMs = millis();
  } else if (cmd.equalsIgnoreCase("p")) {
    paused = !paused;
    Serial.printf("[US] Live output %s.\n", paused ? "PAUSED" : "RESUMED");
  } else {
    printHelp();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: 3x HC-SR04 Ultrasonic Sensor Test ===");
  Serial.printf("Paper   (Blue)   [PCB H4 / US_1] -> TRIG: GPIO %d | ECHO: GPIO %d (via R1)\n",
                PIN_US_PAPER_TRIG, PIN_US_PAPER_ECHO);
  Serial.printf("Glass   (Brown)  [PCB H5 / US_2] -> TRIG: GPIO %d | ECHO: GPIO %d (via R2)\n",
                PIN_US_GLASS_TRIG, PIN_US_GLASS_ECHO);
  Serial.printf("Plastic (Orange) [PCB H6 / US_3] -> TRIG: GPIO %d | ECHO: GPIO %d (via R3)\n",
                PIN_US_PLASTIC_TRIG, PIN_US_PLASTIC_ECHO);
  Serial.printf("Config -> BIN_HEIGHT_CM: %.1f cm | OFFSET: %.1f cm | FULL_ALERT: %d%%\n\n",
                BIN_HEIGHT_CM, BIN_SENSOR_OFFSET_CM, BIN_FULL_PERCENT);
  printHelp();

  initUltrasonic();
  lastPollMs = millis() - POLL_INTERVAL_MS; // Print first reading immediately
}

void loop() {
  handleSerialCommands();

  if (!paused && (millis() - lastPollMs >= POLL_INTERVAL_MS)) {
    lastPollMs = millis();

    // Read raw distances (cm) and fill percentages (%) with anti-crosstalk delays
    BinLevels bins = readAllBins();

    char paperStr[40];
    char glassStr[40];
    char plasticStr[40];

    formatBinReading(paperStr,   sizeof(paperStr),   "Paper",   bins.paperCm,   bins.paperPct);
    formatBinReading(glassStr,   sizeof(glassStr),   "Glass",   bins.glassCm,   bins.glassPct);
    formatBinReading(plasticStr, sizeof(plasticStr), "Plastic", bins.plasticCm, bins.plasticPct);

    Serial.printf("%s | %s | %s\n", paperStr, glassStr, plasticStr);
  }

  delay(20);
}