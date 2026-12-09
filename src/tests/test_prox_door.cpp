#include <Arduino.h>
#include "config.h"

// Expected active states (verify these match your physical hardware & main.cpp)
const int PROX_METAL_STATE = LOW;   // Standard NPN-NO pulls LOW when metal is detected
const int DOOR_OPEN_STATE  = HIGH;  // Pull-up reads HIGH when door opens / switch releases

int lastProxState = -1;
int lastDoorState = -1;
unsigned long lastPrintMs = 0;
const unsigned long HEARTBEAT_MS = 1000;

void printStatus(int proxState, int doorState, const char* tag) {
  bool metalDetected = (proxState == PROX_METAL_STATE);
  bool doorOpen      = (doorState == DOOR_OPEN_STATE);

  Serial.printf("[%s] Prox (GPIO %d): %-4s (%-14s) | Door (GPIO %d): %-4s (%s)\n",
                tag,
                PIN_PROX,    (proxState == HIGH ? "HIGH" : "LOW"),
                (metalDetected ? "METAL DETECTED" : "No Metal"),
                PIN_DOOR_SW, (doorState == HIGH ? "HIGH" : "LOW"),
                (doorOpen ? "DOOR OPEN" : "CLOSED"));
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== TriSort AI: Inductive Proximity & Service Door Switch Test ===");
  Serial.printf("Configured Pins -> PROX: GPIO %d | DOOR_SW: GPIO %d (INPUT_PULLUP)\n\n",
                PIN_PROX, PIN_DOOR_SW);

  pinMode(PIN_PROX, INPUT_PULLUP);
  pinMode(PIN_DOOR_SW, INPUT_PULLUP);

  lastProxState = digitalRead(PIN_PROX);
  lastDoorState = digitalRead(PIN_DOOR_SW);
  printStatus(lastProxState, lastDoorState, "INIT");
}

void loop() {
  int proxState = digitalRead(PIN_PROX);
  int doorState = digitalRead(PIN_DOOR_SW);

  // Print immediately when either sensor changes state (with light debounce)
  if (proxState != lastProxState || doorState != lastDoorState) {
    delay(30); // Debounce mechanical door limit switch
    proxState = digitalRead(PIN_PROX);
    doorState = digitalRead(PIN_DOOR_SW);

    if (proxState != lastProxState || doorState != lastDoorState) {
      lastProxState = proxState;
      lastDoorState = doorState;
      lastPrintMs   = millis();
      printStatus(proxState, doorState, "CHG ");
    }
  } else if (millis() - lastPrintMs >= HEARTBEAT_MS) {
    lastPrintMs = millis();
    printStatus(proxState, doorState, "LIVE");
  }
}