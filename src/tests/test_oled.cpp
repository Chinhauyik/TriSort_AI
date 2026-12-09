#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "oled_ui.h"

void scanI2CBus() {
  Serial.printf("[I2C] Scanning bus (SDA=GPIO %d, SCL=GPIO %d)...\n",
                PIN_OLED_SDA, PIN_OLED_SCL);
  int found = 0;

  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("[I2C] Device found at 0x%02X%s\n",
                    addr, (addr == 0x3C) ? " (SSD1306 OK)" : "");
      found++;
    }
  }

  if (found == 0) {
    Serial.println("[I2C] WARNING: No I2C device found! Check 3V3, GND, D21 (SDA), D22 (SCL).");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TriSort AI: 0.91\" (128x32) OLED Display Test ===");

  // Initialize OLED + run quick I2C check for PCB verification
  initOLED();
  scanI2CBus();

  showStatusScreen("TriSort AI", "OLED Init OK", "Starting UI cycle...");
  delay(2000);
}

void loop() {
  // 1. Clean sorting confirmation screen
  Serial.println("Showing: Sorting Item Screen");
  showStatusScreen("SORTING ITEM", "Plastic & Alu", "Mass: 24.5g");
  delay(2500);

  // 2. Wet/liquid 3-sigma reject screen
  Serial.println("Showing: Wet/Liquid Reject Screen");
  showStatusScreen("WET/LIQUID REJECT", "Heavy: 380g", "Contaminated item");
  delay(2500);

  // 3. Service door safety interlock screen
  Serial.println("Showing: Safety Interlock Screen");
  showStatusScreen("SAFETY INTERLOCK", "Service Door Open", "System Paused");
  delay(2500);

  // 4. Live bin levels (Normal READY state — all bins < 85%)
  Serial.println("Showing: Bin Levels (READY)");
  showBinLevels(35, 60, 45, 1.2f, 2.4f, 0.9f, 18, 2);
  delay(2500);

  // 5. Live bin levels (FULL! state — Plastic bin >= 85%)
  Serial.println("Showing: Bin Levels (FULL!)");
  showBinLevels(35, 60, 90, 1.2f, 2.4f, 3.8f, 24, 3);
  delay(2500);
}