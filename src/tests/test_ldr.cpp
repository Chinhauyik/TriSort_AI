#include <Arduino.h>
#include "config.h"

void setup() {
  Serial.begin(115200);
  Serial.println("=== LDR Light Sensor Test Started ===");

  // GPIO 34 is an input-only ADC pin (12-bit resolution: 0 to 4095)
  pinMode(PIN_LDR, INPUT);
}

void loop() {
  // Read raw analog value (changes when an item blocks light in the cubby)
  int ldrRaw = analogRead(PIN_LDR);

  Serial.printf("LDR Raw Value (GPIO %d): %d\n", PIN_LDR, ldrRaw);
  delay(500);
}