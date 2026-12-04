#include <Arduino.h>     // Required for PlatformIO C++ files
#include "config.h"      // Pin definitions and thresholds
#include "oled_ui.h"     // OLED display UI functions
#include "ultrasonic.h"  // 3x HC-SR04 sensor functions
#include "comms.h"       // Wi-Fi, Telegram, and Firebase functions

void setup() {
  Serial.begin(115200);  // Initialize Serial Monitor at 115200 baud
  initOLED();            // Initialize I2C OLED display and show ready screen
  initUltrasonic();      // Configure Trig/Echo pins for all 3 ultrasonic sensors
  initWiFi();            // Connect to 2.4 GHz Wi-Fi
}

void loop() {
  // 1. Read distances (cm) and fill percentages (%) from all 3 HC-SR04 sensors
  BinLevels bins = readAllBins();

  // 2. Print live readings to the Serial Monitor for debugging
  Serial.printf("Paper: %.1fcm (%d%%) | Glass: %.1fcm (%d%%) | Plastic: %.1fcm (%d%%)\n",
                bins.paperCm, bins.paperPct,
                bins.glassCm, bins.glassPct,
                bins.plasticCm, bins.plasticPct);

  // 3. Update the physical OLED screen with current fill percentages
  showBinLevels(bins.paperPct, bins.glassPct, bins.plasticPct);

  // 4. Check thresholds for Telegram alerts and sync live data to Firebase
  //    (0.0 values are placeholders for cumulative mass in kg until HX711 is integrated)
  checkAndAlertBins(bins.paperPct, bins.glassPct, bins.plasticPct, 0.0, 0.0, 0.0);
  pushBinLevelsToFirebase(bins.paperPct, bins.glassPct, bins.plasticPct, 0.0, 0.0, 0.0);

  // 5. Wait 2 seconds before the next sensor cycle
  delay(2000);
}