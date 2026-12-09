/**
 * @file test_prox_door.cpp
 * @brief Standalone test for M12 Inductive Proximity Sensor (PCB J7, GPIO 32),
 *        Service Door Limit Switch (PCB J5, GPIO 23), and optional Buzzer check (PCB J4, GPIO 19).
 */
#include <Arduino.h>
#include "config.h"

#ifndef BUZZ_OK_MS
#define BUZZ_OK_MS 150
#endif

#ifndef BUZZ_REJECT_MS
#define BUZZ_REJECT_MS 600
#endif

// Expected active states (verify these match your physical hardware & main.cpp)
int proxMetalState = LOW;   // Standard NPN-NO pulls LOW when metal is detected
int doorOpenState  = HIGH;  // INPUT_PULLUP reads HIGH when door opens / switch releases

int lastProxState = -1;
int lastDoorState = -1;
unsigned long metalCount = 0;
unsigned long doorOpenCount = 0;

unsigned long lastPrintMs = 0;
const unsigned long HEARTBEAT_MS = 1000;

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  p -> Flip proximity metal polarity (LOW <-> HIGH)");
  Serial.println("  d -> Flip door-open polarity (HIGH <-> LOW)");
#ifdef PIN_BUZZER
  Serial.println("  b -> Test ACTIVE buzzer on J4 (short OK + long REJECT pulse)");
  Serial.println("  t -> Test PASSIVE buzzer on J4 (2kHz OK + 1kHz REJECT tone)");
#endif
  Serial.println("  r -> Reset detection counters\n");
}

void printStatus(int proxState, int doorState, const char* tag) {
  bool metalDetected = (proxState == proxMetalState);
  bool doorOpen      = (doorState == doorOpenState);

  Serial.printf("[%s] Prox J7 (GPIO %d): %-4s (%-14s, cnt:%lu) | Door J5 (GPIO %d): %-4s (%-9s, cnt:%lu)\n",
                tag,
                PIN_PROX,    (proxState == HIGH ? "HIGH" : "LOW"),
                (metalDetected ? "METAL DETECTED" : "No Metal"), metalCount,
                PIN_DOOR_SW, (doorState == HIGH ? "HIGH" : "LOW"),
                (doorOpen ? "DOOR OPEN" : "CLOSED"), doorOpenCount);
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.equalsIgnoreCase("p")) {
    proxMetalState = (proxMetalState == LOW) ? HIGH : LOW;
    Serial.printf("[PROX] Metal-detected polarity set to %s.\n",
                  (proxMetalState == HIGH) ? "HIGH" : "LOW");
    printStatus(lastProxState, lastDoorState, "CFG ");
  } else if (cmd.equalsIgnoreCase("d")) {
    doorOpenState = (doorOpenState == HIGH) ? LOW : HIGH;
    Serial.printf("[DOOR] Door-open polarity set to %s (match DOOR_OPEN_STATE in main.cpp).\n",
                  (doorOpenState == HIGH) ? "HIGH" : "LOW");
    printStatus(lastProxState, lastDoorState, "CFG ");
#ifdef PIN_BUZZER
  } else if (cmd.equalsIgnoreCase("b")) {
    Serial.printf("[BUZZ] Active buzzer test on J4 (GPIO %d): OK (%dms) -> REJECT (%dms)\n",
                  PIN_BUZZER, BUZZ_OK_MS, BUZZ_REJECT_MS);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(BUZZ_OK_MS);
    digitalWrite(PIN_BUZZER, LOW);
    delay(250);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(BUZZ_REJECT_MS);
    digitalWrite(PIN_BUZZER, LOW);
  } else if (cmd.equalsIgnoreCase("t")) {
    Serial.printf("[BUZZ] Passive buzzer tone test on J4 (GPIO %d): 2000Hz -> 1000Hz\n",
                  PIN_BUZZER);
    tone(PIN_BUZZER, 2000, BUZZ_OK_MS);
    delay(BUZZ_OK_MS + 250);
    tone(PIN_BUZZER, 1000, BUZZ_REJECT_MS);
    delay(BUZZ_REJECT_MS + 50);
    noTone(PIN_BUZZER);
#endif
  } else if (cmd.equalsIgnoreCase("r")) {
    metalCount = 0;
    doorOpenCount = 0;
    Serial.println("[TEST] Counters reset.");
    printStatus(lastProxState, lastDoorState, "RST ");
  } else {
    printHelp();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: Inductive Proximity, Door Switch & Buzzer Test ===");
  Serial.printf("PROX    -> PCB J7 (M12_INDUCTIVE) : GPIO %d (INPUT_PULLUP | NPN only!)\n", PIN_PROX);
  Serial.printf("DOOR_SW -> PCB J5 (BTN_GLASS)     : GPIO %d (INPUT_PULLUP)\n", PIN_DOOR_SW);
#ifdef PIN_BUZZER
  Serial.printf("BUZZER  -> PCB J4 (BTN_PAPER)     : GPIO %d (OUTPUT)\n", PIN_BUZZER);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
#endif
  Serial.println();
  printHelp();

  pinMode(PIN_PROX, INPUT_PULLUP);
  pinMode(PIN_DOOR_SW, INPUT_PULLUP);

  lastProxState = digitalRead(PIN_PROX);
  lastDoorState = digitalRead(PIN_DOOR_SW);
  lastPrintMs   = millis();
  printStatus(lastProxState, lastDoorState, "INIT");
}

void loop() {
  handleSerialCommands();

  int proxState = digitalRead(PIN_PROX);
  int doorState = digitalRead(PIN_DOOR_SW);

  // Print immediately when either sensor changes state (with 30ms debounce)
  if (proxState != lastProxState || doorState != lastDoorState) {
    delay(30);
    proxState = digitalRead(PIN_PROX);
    doorState = digitalRead(PIN_DOOR_SW);

    if (proxState != lastProxState || doorState != lastDoorState) {
      if (proxState != lastProxState && proxState == proxMetalState) {
        metalCount++;
      }
      if (doorState != lastDoorState && doorState == doorOpenState) {
        doorOpenCount++;
      }

      lastProxState = proxState;
      lastDoorState = doorState;
      lastPrintMs   = millis();
      printStatus(proxState, doorState, "CHG ");
    }
  } else if (millis() - lastPrintMs >= HEARTBEAT_MS) {
    lastPrintMs = millis();
    printStatus(proxState, doorState, "LIVE");
  }

  delay(10);
}