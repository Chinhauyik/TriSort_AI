#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

Servo diverter;  // Chute diverter servo (GPIO 13)
Servo trapdoor;  // Cubby drop-door servo (GPIO 14)

void setup() {
  Serial.begin(115200);
  Serial.println("=== MG996R Servo Test Started ===");

  // Attach both servos to the GPIO pins defined in config.h
  diverter.attach(PIN_SERVO_DIVERTER);
  trapdoor.attach(PIN_SERVO_TRAPDOOR);

  // Start with trapdoor closed
  trapdoor.write(ANGLE_TRAP_CLOSE);
  delay(1000);
}

void loop() {
  // 1. Move diverter to Paper compartment (90 deg per flowchart)
  Serial.printf("Diverter -> %d deg (PAPER)\n", ANGLE_PAPER);
  diverter.write(ANGLE_PAPER);
  delay(1500);

  // 2. Move diverter to Glass compartment (45 deg per flowchart)
  Serial.printf("Diverter -> %d deg (GLASS)\n", ANGLE_GLASS);
  diverter.write(ANGLE_GLASS);
  delay(1500);

  // 3. Move diverter to Plastic / Can compartment (0 deg per flowchart)
  Serial.printf("Diverter -> %d deg (PLASTIC/CAN)\n", ANGLE_PLASTIC);
  diverter.write(ANGLE_PLASTIC);
  delay(1500);

  // 4. Open trapdoor to drop item, then close it
  Serial.printf("Trapdoor -> %d deg (OPEN)\n", ANGLE_TRAP_OPEN);
  trapdoor.write(ANGLE_TRAP_OPEN);
  delay(1500);

  Serial.printf("Trapdoor -> %d deg (CLOSED)\n", ANGLE_TRAP_CLOSE);
  trapdoor.write(ANGLE_TRAP_CLOSE);
  delay(2000);
}