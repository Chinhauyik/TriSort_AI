/**
 * @file ultrasonic.cpp
 * @brief HC-SR04 ultrasonic distance and fill-percentage implementation for all 3 bins.
 *        Includes 3-sample median filtering, timeout detection, and mounting offset compensation.
 */
#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "ultrasonic.h"

// Optional mounting offset (cm): adjust if sensor is mounted above the bin rim
#ifndef BIN_SENSOR_OFFSET_CM
  #define BIN_SENSOR_OFFSET_CM 0.0f
#endif

static const unsigned long ECHO_TIMEOUT_US   = 30000UL; // ~5 m max range timeout
static const unsigned long SAMPLE_DELAY_MS   = 40UL;    // Prevents enclosed-bin echo reverberation
static const unsigned long CROSSTALK_DELAY_MS = 60UL;   // Delay between adjacent bins

void initUltrasonic() {
  // Configure trigger pins as outputs and echo pins as inputs
  pinMode(PIN_US_PAPER_TRIG, OUTPUT);   pinMode(PIN_US_PAPER_ECHO, INPUT);
  pinMode(PIN_US_GLASS_TRIG, OUTPUT);   pinMode(PIN_US_GLASS_ECHO, INPUT);
  pinMode(PIN_US_PLASTIC_TRIG, OUTPUT); pinMode(PIN_US_PLASTIC_ECHO, INPUT);

  // Ensure all trigger pins start LOW to avoid stray pulses
  digitalWrite(PIN_US_PAPER_TRIG, LOW);
  digitalWrite(PIN_US_GLASS_TRIG, LOW);
  digitalWrite(PIN_US_PLASTIC_TRIG, LOW);
}

/**
 * @brief Takes a single raw ultrasonic range measurement in centimeters.
 * @return Adjusted distance in cm (>= 0.0f), or -1.0f on timeout/sensor error.
 */
static float readSingleDistanceCm(int trigPin, int echoPin) {
  // Send a 10-microsecond HIGH pulse to trigger the ultrasonic burst
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Read echo pulse duration with timeout to prevent blocking
  unsigned long duration = pulseIn(echoPin, HIGH, ECHO_TIMEOUT_US);
  if (duration == 0) return -1.0f; // Timeout: sensor unplugged, no 5V, or echo divider fault

  // Convert round-trip time (us) to one-way distance (cm) using speed of sound (0.0343 cm/us)
  float rawCm = (duration * 0.0343f) / 2.0f;

  // Apply mounting offset (do NOT cap at BIN_HEIGHT_CM so real bin depth can be calibrated)
  float adjustedCm = rawCm - BIN_SENSOR_OFFSET_CM;
  return (adjustedCm < 0.0f) ? 0.0f : adjustedCm;
}

float readDistanceCm(int trigPin, int echoPin) {
  float valid[3];
  int validCount = 0;

  // Take 3 samples spaced 40ms apart to reject bounce noise without reverberation
  for (int i = 0; i < 3; i++) {
    float d = readSingleDistanceCm(trigPin, echoPin);
    if (d >= 0.0f) {
      valid[validCount++] = d;
    }
    if (i < 2) delay(SAMPLE_DELAY_MS);
  }

  if (validCount == 0) return -1.0f; // All 3 pings timed out -> hardware/wiring error
  if (validCount == 1) return valid[0];
  if (validCount == 2) return (valid[0] + valid[1]) * 0.5f;

  // Return the median of all 3 valid samples
  float s1 = valid[0], s2 = valid[1], s3 = valid[2];
  if ((s1 <= s2 && s2 <= s3) || (s3 <= s2 && s2 <= s1)) return s2;
  if ((s2 <= s1 && s1 <= s3) || (s3 <= s1 && s1 <= s2)) return s1;
  return s3;
}

int distanceToPercent(float distanceCm) {
  // Safe fallback: a timed-out sensor (-1.0f) reports 0% instead of triggering false FULL alerts
  if (distanceCm < 0.0f || BIN_HEIGHT_CM <= 0.0f) return 0;

  float filled = BIN_HEIGHT_CM - distanceCm;
  int pct = (int)lroundf((filled / BIN_HEIGHT_CM) * 100.0f);
  return constrain(pct, 0, 100);
}

BinLevels readAllBins() {
  BinLevels levels;

  // Read Paper bin, then pause to avoid ultrasonic echo crosstalk
  levels.paperCm  = readDistanceCm(PIN_US_PAPER_TRIG, PIN_US_PAPER_ECHO);
  levels.paperPct = distanceToPercent(levels.paperCm);
  delay(CROSSTALK_DELAY_MS);

  // Read Glass bin, then pause to avoid crosstalk
  levels.glassCm  = readDistanceCm(PIN_US_GLASS_TRIG, PIN_US_GLASS_ECHO);
  levels.glassPct = distanceToPercent(levels.glassCm);
  delay(CROSSTALK_DELAY_MS);

  // Read Plastic & Aluminium bin
  levels.plasticCm  = readDistanceCm(PIN_US_PLASTIC_TRIG, PIN_US_PLASTIC_ECHO);
  levels.plasticPct = distanceToPercent(levels.plasticCm);

  return levels;
}