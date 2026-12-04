#include <Arduino.h>
#include "ultrasonic.h"

void setup() {
  Serial.begin(115200);
  Serial.println("=== 3x HC-SR04 Ultrasonic Sensor Test Started ===");

  // Configure Trigger (OUTPUT) and Echo (INPUT) pins for all 3 sensors
  initUltrasonic();
}

void loop() {
  // Read raw distances (cm) and fill percentages (%) with anti-crosstalk delays
  BinLevels bins = readAllBins();

  // Print all 3 bin readings to the Serial Monitor for calibration checks
  Serial.printf("Paper: %5.1f cm (%3d%%) | Glass: %5.1f cm (%3d%%) | Plastic: %5.1f cm (%3d%%)\n",
                bins.paperCm, bins.paperPct,
                bins.glassCm, bins.glassPct,
                bins.plasticCm, bins.plasticPct);

  delay(1000); // Update once per second
}