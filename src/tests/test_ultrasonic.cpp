#include <Arduino.h>
#include "config.h"
#include "ultrasonic.h"

void formatBinReading(char* buf, size_t len, const char* label, float cm, int pct) {
  if (cm <= 0.0f) {
    snprintf(buf, len, "%s:  ERR  (---%%)", label);
  } else {
    snprintf(buf, len, "%s: %5.1f cm (%3d%%%s)",
             label, cm, pct, (pct >= BIN_FULL_PERCENT) ? " FULL!" : "");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: 3x HC-SR04 Ultrasonic Sensor Test ===");
  Serial.printf("Paper   (Blue)  -> TRIG: GPIO %d | ECHO: GPIO %d\n", PIN_US_PAPER_TRIG,   PIN_US_PAPER_ECHO);
  Serial.printf("Glass   (Brown) -> TRIG: GPIO %d | ECHO: GPIO %d\n", PIN_US_GLASS_TRIG,   PIN_US_GLASS_ECHO);
  Serial.printf("Plastic (Orange)-> TRIG: GPIO %d | ECHO: GPIO %d\n", PIN_US_PLASTIC_TRIG, PIN_US_PLASTIC_ECHO);
  Serial.printf("Config -> BIN_HEIGHT_CM: %.1f cm | OFFSET: %.1f cm | FULL_ALERT: %d%%\n\n",
                BIN_HEIGHT_CM, BIN_SENSOR_OFFSET_CM, BIN_FULL_PERCENT);

  initUltrasonic();
}

void loop() {
  // Read raw distances (cm) and fill percentages (%) with anti-crosstalk delays
  BinLevels bins = readAllBins();

  char paperStr[32];
  char glassStr[32];
  char plasticStr[32];

  formatBinReading(paperStr,   sizeof(paperStr),   "Paper",   bins.paperCm,   bins.paperPct);
  formatBinReading(glassStr,   sizeof(glassStr),   "Glass",   bins.glassCm,   bins.glassPct);
  formatBinReading(plasticStr, sizeof(plasticStr), "Plastic", bins.plasticCm, bins.plasticPct);

  Serial.printf("%s | %s | %s\n", paperStr, glassStr, plasticStr);

  delay(1000);
}