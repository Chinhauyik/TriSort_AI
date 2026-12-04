#include <Arduino.h>
#include "oled_ui.h"

void setup() {
  Serial.begin(115200);
  Serial.println("=== OLED Display Test Started ===");

  // Initialize I2C and display the default READY screen
  initOLED();
  delay(2000);
}

void loop() {
  // 1. Test the "Hidden Liquid Detected" alert screen from the flowchart
  Serial.println("Showing: Liquid Alert Screen");
  showStatusScreen("TRISORT AI", "WET ITEM!", "Please Empty Liquid");
  delay(2500);

  // 2. Test the "Service Door Opened" pause screen
  Serial.println("Showing: Service Door Paused Screen");
  showStatusScreen("TRISORT AI", "PAUSED", "Service Door Open");
  delay(2500);

  // 3. Test the live bin fill levels screen with sample percentages, masses, and counts
  Serial.println("Showing: Sample Bin Levels");
  showBinLevels(35, 60, 90, 1.25f, 2.40f, 3.80f, 18, 2);
  delay(2500);
}