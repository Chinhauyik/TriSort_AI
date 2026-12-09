/**
 * @file test_servos.cpp
 * @brief Standalone test & angle-calibration tool for 3x MG996R servos
 *        (PCB H1/GPIO 4, H2/GPIO 5, H3/GPIO 18 powered via J1 6V_IN)
 *        and Buzzer (repurposed PCB J4/GPIO 19).
 */
#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

// Default buzzer type: false = ACTIVE buzzer, true = PASSIVE buzzer (toggle live with 'm')
bool buzzerIsPassive = false;

// Standard MG996R pulse width range (microseconds)
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2400;

Servo diverter1;  // PCB H1 (SERVO_1): Primary chute diverter
Servo trapdoor;   // PCB H2 (SERVO_2): Inlet drop-door
Servo diverter2;  // PCB H3 (SERVO_3): Secondary / wet-reject diverter

bool autoSweep = true;

void beepBuzzer(int durationMs, int freqHz = 2000) {
  if (buzzerIsPassive) {
    tone(PIN_BUZZER, freqHz, durationMs);
    delay(durationMs);
    noTone(PIN_BUZZER);
  } else {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(durationMs);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void moveAllHome() {
  Serial.println("[HOME] Moving all 3 servos sequentially to safe idle positions...");
  trapdoor.write(ANGLE_TRAP_CLOSE);
  delay(400);
  diverter1.write(ANGLE_PAPER);
  delay(400);
  diverter2.write(ANGLE_DIVERTER2_IDLE);
  delay(400);
}

void printHelp() {
  Serial.println("\n--- Serial Commands (115200 baud) ---");
  Serial.printf("  1 <deg>  -> Move Servo 1 [H1 Diverter 1, GPIO %2d] to 0-180\n", PIN_SERVO_DIVERTER);
  Serial.printf("  2 <deg>  -> Move Servo 2 [H2 Trapdoor,   GPIO %2d] to 0-180\n", PIN_SERVO_TRAPDOOR);
  Serial.printf("  3 <deg>  -> Move Servo 3 [H3 Diverter 2, GPIO %2d] to 0-180\n", PIN_SERVO_DIVERTER_2);
  Serial.printf("  b        -> Test buzzer  [J4 BTN_PAPER,  GPIO %2d] (OK + REJECT beep)\n", PIN_BUZZER);
  Serial.println("  m        -> Toggle buzzer mode (ACTIVE <-> PASSIVE)");
  Serial.println("  h        -> Pause sweep & return all servos to safe home");
  Serial.println("  p        -> Pause auto-sweep (manual calibration mode)");
  Serial.println("  a        -> Resume auto-sweep");
  Serial.println("-------------------------------------\n");
}

void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  if (cmd.length() == 0) return;

  if (cmd.equalsIgnoreCase("a")) {
    autoSweep = true;
    Serial.println("[MODE] Auto-sweep RESUMED.");
  } else if (cmd.equalsIgnoreCase("p")) {
    autoSweep = false;
    Serial.println("[MODE] Auto-sweep PAUSED. Use '1 <deg>', '2 <deg>', '3 <deg>' to tune angles.");
  } else if (cmd.equalsIgnoreCase("h")) {
    autoSweep = false;
    moveAllHome();
  } else if (cmd.equalsIgnoreCase("m")) {
    buzzerIsPassive = !buzzerIsPassive;
    Serial.printf("[BUZZER] Mode switched to %s.\n", buzzerIsPassive ? "PASSIVE (PWM tone)" : "ACTIVE (DC pulse)");
  } else if (cmd.equalsIgnoreCase("b")) {
    Serial.printf("[BUZZER] Short OK beep (%dms)...\n", BUZZ_OK_MS);
    beepBuzzer(BUZZ_OK_MS, 2200);
    delay(250);
    Serial.printf("[BUZZER] Long REJECT beep (%dms)...\n", BUZZ_REJECT_MS);
    beepBuzzer(BUZZ_REJECT_MS, 1000);
  } else if (cmd.startsWith("1 ") || cmd.startsWith("2 ") || cmd.startsWith("3 ")) {
    int servoId = cmd.charAt(0) - '0';
    int parsedAngle = 0;

    if (sscanf(cmd.c_str() + 2, "%d", &parsedAngle) != 1) {
      Serial.println("[ERROR] Invalid angle. Example: 1 90");
      return;
    }

    autoSweep = false;
    int angle = constrain(parsedAngle, 0, 180);

    if (servoId == 1) {
      diverter1.write(angle);
      Serial.printf("[MANUAL] Servo 1 [H1 Diverter 1, GPIO %d] -> %d deg\n", PIN_SERVO_DIVERTER, angle);
    } else if (servoId == 2) {
      trapdoor.write(angle);
      Serial.printf("[MANUAL] Servo 2 [H2 Trapdoor,   GPIO %d] -> %d deg\n", PIN_SERVO_TRAPDOOR, angle);
    } else if (servoId == 3) {
      diverter2.write(angle);
      Serial.printf("[MANUAL] Servo 3 [H3 Diverter 2, GPIO %d] -> %d deg\n", PIN_SERVO_DIVERTER_2, angle);
    }
  } else {
    printHelp();
  }
}

// Responsive delay so manual commands interrupt auto-sweep immediately
bool waitOrAbort(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    handleSerialCommands();
    if (!autoSweep) return false;
    delay(20);
  }
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== TriSort AI: 3x MG996R Servos & Buzzer Test (PCB H1-H3, J4) ===");
  Serial.println("Ensure external 6V supply is connected to PCB J1 (6V_IN) with common GND!");
  Serial.printf("H1 (SERVO_1): GPIO %d | H2 (SERVO_2): GPIO %d | H3 (SERVO_3): GPIO %d | J4 (BUZZER): GPIO %d\n",
                PIN_SERVO_DIVERTER, PIN_SERVO_TRAPDOOR, PIN_SERVO_DIVERTER_2, PIN_BUZZER);

  // Configure buzzer OFF immediately
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Allocate dedicated ESP32 LEDC timers 0-2 for servos (leaves timer 3 free for passive buzzer tone())
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);

  diverter1.setPeriodHertz(50);
  trapdoor.setPeriodHertz(50);
  diverter2.setPeriodHertz(50);

  diverter1.attach(PIN_SERVO_DIVERTER,   SERVO_MIN_US, SERVO_MAX_US);
  trapdoor.attach(PIN_SERVO_TRAPDOOR,    SERVO_MIN_US, SERVO_MAX_US);
  diverter2.attach(PIN_SERVO_DIVERTER_2, SERVO_MIN_US, SERVO_MAX_US);

  moveAllHome();
  beepBuzzer(BUZZ_OK_MS, 2200);
  printHelp();
}

void loop() {
  handleSerialCommands();
  if (!autoSweep) {
    delay(20);
    return;
  }

  // --- Servo 1: Primary Diverter (PCB H1) ---
  Serial.printf("[SWEEP] Servo 1 [H1, GPIO %d] -> %d deg (PAPER)\n", PIN_SERVO_DIVERTER, ANGLE_PAPER);
  diverter1.write(ANGLE_PAPER);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 1 [H1, GPIO %d] -> %d deg (GLASS)\n", PIN_SERVO_DIVERTER, ANGLE_GLASS);
  diverter1.write(ANGLE_GLASS);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 1 [H1, GPIO %d] -> %d deg (PLASTIC/CAN)\n", PIN_SERVO_DIVERTER, ANGLE_PLASTIC);
  diverter1.write(ANGLE_PLASTIC);
  if (!waitOrAbort(1500)) return;

  // --- Servo 2: Trapdoor (PCB H2) ---
  Serial.printf("[SWEEP] Servo 2 [H2, GPIO %d] -> %d deg (OPEN)\n", PIN_SERVO_TRAPDOOR, ANGLE_TRAP_OPEN);
  trapdoor.write(ANGLE_TRAP_OPEN);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 2 [H2, GPIO %d] -> %d deg (CLOSED)\n", PIN_SERVO_TRAPDOOR, ANGLE_TRAP_CLOSE);
  trapdoor.write(ANGLE_TRAP_CLOSE);
  if (!waitOrAbort(1500)) return;

  // --- Servo 3: Secondary / Wet-Reject Diverter (PCB H3) ---
  Serial.printf("[SWEEP] Servo 3 [H3, GPIO %d] -> %d deg (LEFT / WET REJECT)\n", PIN_SERVO_DIVERTER_2, ANGLE_DIVERTER2_LEFT);
  diverter2.write(ANGLE_DIVERTER2_LEFT);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 3 [H3, GPIO %d] -> %d deg (RIGHT / CLEAN)\n", PIN_SERVO_DIVERTER_2, ANGLE_DIVERTER2_RIGHT);
  diverter2.write(ANGLE_DIVERTER2_RIGHT);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 3 [H3, GPIO %d] -> %d deg (IDLE)\n", PIN_SERVO_DIVERTER_2, ANGLE_DIVERTER2_IDLE);
  diverter2.write(ANGLE_DIVERTER2_IDLE);
  if (!waitOrAbort(1000)) return;

  // --- Buzzer Check (PCB J4) ---
  Serial.printf("[SWEEP] Buzzer [J4, GPIO %d] -> Short OK beep\n", PIN_BUZZER);
  beepBuzzer(BUZZ_OK_MS, 2200);
  if (!waitOrAbort(400)) return;

  Serial.printf("[SWEEP] Buzzer [J4, GPIO %d] -> Long REJECT beep\n", PIN_BUZZER);
  beepBuzzer(BUZZ_REJECT_MS, 1000);
  waitOrAbort(2000);
}