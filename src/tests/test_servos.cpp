#include <Arduino.h>
#include <ESP32Servo.h>
#include "config.h"

// Set to true if your buzzer is PASSIVE (needs PWM frequency); false for ACTIVE buzzer
const bool BUZZER_IS_PASSIVE = false;

// Standard MG996R pulse width range (microseconds)
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2400;

Servo diverter1;  // Servo 1: Primary chute diverter (GPIO 13)
Servo trapdoor;   // Servo 2: Inlet drop-door (GPIO 14)
Servo diverter2;  // Servo 3: Secondary / wet-reject diverter (GPIO 32)

bool autoSweep = true;

void beepBuzzer(int durationMs, int freqHz = 2000) {
  if (BUZZER_IS_PASSIVE) {
    tone(PIN_BUZZER, freqHz, durationMs);
    delay(durationMs);
    noTone(PIN_BUZZER);
  } else {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(durationMs);
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void printHelp() {
  Serial.println("\n--- Serial Commands (115200 baud) ---");
  Serial.println("  1 <deg>  -> Move Servo 1 (Diverter 1, GPIO 13) to 0-180");
  Serial.println("  2 <deg>  -> Move Servo 2 (Trapdoor,   GPIO 14) to 0-180");
  Serial.println("  3 <deg>  -> Move Servo 3 (Diverter 2, GPIO 32) to 0-180");
  Serial.println("  b        -> Test buzzer (short OK + long REJECT beep)");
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
  } else if (cmd.equalsIgnoreCase("b")) {
    Serial.println("[BUZZER] Short OK beep...");
    beepBuzzer(BUZZ_OK_MS, 2200);
    delay(250);
    Serial.println("[BUZZER] Long REJECT beep...");
    beepBuzzer(BUZZ_REJECT_MS, 1000);
  } else if (cmd.startsWith("1 ") || cmd.startsWith("2 ") || cmd.startsWith("3 ")) {
    autoSweep = false;
    int servoId = cmd.charAt(0) - '0';
    int angle   = constrain(cmd.substring(2).toInt(), 0, 180);

    if (servoId == 1) {
      diverter1.write(angle);
      Serial.printf("[MANUAL] Servo 1 (Diverter 1, GPIO %d) -> %d deg\n", PIN_SERVO_DIVERTER, angle);
    } else if (servoId == 2) {
      trapdoor.write(angle);
      Serial.printf("[MANUAL] Servo 2 (Trapdoor,   GPIO %d) -> %d deg\n", PIN_SERVO_TRAPDOOR, angle);
    } else if (servoId == 3) {
      diverter2.write(angle);
      Serial.printf("[MANUAL] Servo 3 (Diverter 2, GPIO %d) -> %d deg\n", PIN_SERVO_DIVERTER_2, angle);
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
  Serial.println("\n=== TriSort AI: 3x MG996R Servos & Buzzer Test ===");
  Serial.println("Ensure external 5V-6V servo supply (V_SERVO) and common GND are connected!");

  // Configure buzzer
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);

  // Allocate dedicated ESP32 LEDC timers for all 3 servos
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);

  diverter1.setPeriodHertz(50);
  trapdoor.setPeriodHertz(50);
  diverter2.setPeriodHertz(50);

  diverter1.attach(PIN_SERVO_DIVERTER,   SERVO_MIN_US, SERVO_MAX_US);
  trapdoor.attach(PIN_SERVO_TRAPDOOR,    SERVO_MIN_US, SERVO_MAX_US);
  diverter2.attach(PIN_SERVO_DIVERTER_2, SERVO_MIN_US, SERVO_MAX_US);

  // Move sequentially to safe home positions (avoids simultaneous startup surge)
  trapdoor.write(ANGLE_TRAP_CLOSE);
  delay(400);
  diverter1.write(ANGLE_PAPER);
  delay(400);
  diverter2.write(ANGLE_DIVERTER2_IDLE);
  delay(400);

  beepBuzzer(BUZZ_OK_MS, 2200);
  printHelp();
}

void loop() {
  handleSerialCommands();
  if (!autoSweep) {
    delay(20);
    return;
  }

  // --- Servo 1: Primary Diverter (GPIO 13) ---
  Serial.printf("[SWEEP] Servo 1 (Diverter 1) -> %d deg (PAPER)\n", ANGLE_PAPER);
  diverter1.write(ANGLE_PAPER);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 1 (Diverter 1) -> %d deg (GLASS)\n", ANGLE_GLASS);
  diverter1.write(ANGLE_GLASS);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 1 (Diverter 1) -> %d deg (PLASTIC/CAN)\n", ANGLE_PLASTIC);
  diverter1.write(ANGLE_PLASTIC);
  if (!waitOrAbort(1500)) return;

  // --- Servo 2: Trapdoor (GPIO 14) ---
  Serial.printf("[SWEEP] Servo 2 (Trapdoor)   -> %d deg (OPEN)\n", ANGLE_TRAP_OPEN);
  trapdoor.write(ANGLE_TRAP_OPEN);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 2 (Trapdoor)   -> %d deg (CLOSED)\n", ANGLE_TRAP_CLOSE);
  trapdoor.write(ANGLE_TRAP_CLOSE);
  if (!waitOrAbort(1500)) return;

  // --- Servo 3: Secondary / Wet-Reject Diverter (GPIO 32) ---
  Serial.printf("[SWEEP] Servo 3 (Diverter 2) -> %d deg (LEFT / WET REJECT)\n", ANGLE_DIVERTER2_LEFT);
  diverter2.write(ANGLE_DIVERTER2_LEFT);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 3 (Diverter 2) -> %d deg (RIGHT / CLEAN)\n", ANGLE_DIVERTER2_RIGHT);
  diverter2.write(ANGLE_DIVERTER2_RIGHT);
  if (!waitOrAbort(1500)) return;

  Serial.printf("[SWEEP] Servo 3 (Diverter 2) -> %d deg (IDLE)\n", ANGLE_DIVERTER2_IDLE);
  diverter2.write(ANGLE_DIVERTER2_IDLE);
  if (!waitOrAbort(1000)) return;

  // --- Buzzer Check (GPIO 4) ---
  Serial.println("[SWEEP] Buzzer -> Short OK beep");
  beepBuzzer(BUZZ_OK_MS, 2200);
  if (!waitOrAbort(400)) return;

  Serial.println("[SWEEP] Buzzer -> Long REJECT beep");
  beepBuzzer(BUZZ_REJECT_MS, 1000);
  waitOrAbort(2000);
}