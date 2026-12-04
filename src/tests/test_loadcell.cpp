#include <Arduino.h>
#include "HX711.h"
#include "config.h"

HX711 scale; // Create HX711 load cell amplifier object

void setup() {
  Serial.begin(115200);
  Serial.println("=== HX711 Load Cell Test Started ===");

  // Initialize HX711 using DT (GPIO 18) and SCK (GPIO 19)
  scale.begin(PIN_HX711_DT, PIN_HX711_SCK);

  Serial.println("Taring... keep the scale empty.");
  delay(1000);
  scale.tare(); // Zero out the empty cubby weight
  Serial.println("Tare complete. Place an item on the scale.");
}

void loop() {
  // Check if HX711 is communicating properly before reading
  if (scale.is_ready()) {
    // Average 5 readings to reduce noise (raw offset value until calibration factor is set)
    long rawReading = scale.get_units(5);
    Serial.printf("HX711 Reading (raw offset): %ld\n", rawReading);
  } else {
    Serial.println("HX711 not found. Check DT/SCK and 3.3V/GND wiring.");
  }

  delay(500);
}