#include <Arduino.h>
#include "config.h"

void setup() {
  Serial.begin(115200);
  Serial.println("=== Inductive Proximity & Service Door Switch Test Started ===");

  // Use internal pull-up resistors (active LOW when triggered)
  pinMode(PIN_PROX, INPUT_PULLUP);
  pinMode(PIN_DOOR_SW, INPUT_PULLUP);
}

void loop() {
  // Read digital states of both sensors
  int proxState = digitalRead(PIN_PROX);
  int doorState = digitalRead(PIN_DOOR_SW);

  // Print human-readable status to Serial Monitor
  Serial.printf("Proximity (GPIO %d): %-14s | Door Switch (GPIO %d): %s\n",
                PIN_PROX, (proxState == LOW ? "METAL DETECTED" : "No Metal"),
                PIN_DOOR_SW, (doorState == LOW ? "PRESSED/CLOSED" : "OPEN"));

  delay(500);
}