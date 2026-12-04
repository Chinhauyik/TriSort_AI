/**
 * @file ultrasonic.cpp
 * @brief HC-SR04 ultrasonic distance and fill-percentage implementation for all 3 bins.
 *        Includes 3-sample median filtering and mounting offset compensation.
 */
#include <Arduino.h>
#include "config.h"
#include "ultrasonic.h"

// Optional mounting offset (cm): adjust if sensor is mounted slightly above/below bin reference
#ifndef BIN_SENSOR_OFFSET_CM
  #define BIN_SENSOR_OFFSET_CM 0.0f
#endif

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
 */
static float readSingleDistanceCm(int trigPin, int echoPin) {
  // Send a 10-microsecond HIGH pulse to trigger the ultrasonic burst
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Read echo pulse duration with a 30ms timeout to prevent blocking
  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return BIN_HEIGHT_CM; // Timeout fallback: assume empty bin

  // Convert round-trip time (us) to one-way distance (cm) using speed of sound (0.0343 cm/us)
  float rawCm = (duration * 0.0343f) / 2.0f;

  // Apply mounting offset and clamp to valid physical range
  float adjustedCm = rawCm - BIN_SENSOR_OFFSET_CM;
  return constrain(adjustedCm, 0.0f, BIN_HEIGHT_CM);
}

float readDistanceCm(int trigPin, int echoPin) {
  // Take 3 quick samples spaced 10ms apart to reject single-ping bounce/noise
  float s1 = readSingleDistanceCm(trigPin, echoPin);
  delay(10);
  float s2 = readSingleDistanceCm(trigPin, echoPin);
  delay(10);
  float s3 = readSingleDistanceCm(trigPin, echoPin);

  // Return the median (middle) value among s1, s2, and s3
  if ((s1 <= s2 && s2 <= s3) || (s3 <= s2 && s2 <= s1)) return s2;
  if ((s2 <= s1 && s1 <= s3) || (s3 <= s1 && s1 <= s2)) return s1;
  return s3;
}

int distanceToPercent(float distanceCm) {
  float filled = BIN_HEIGHT_CM - distanceCm;
  int pct = (int)((filled / BIN_HEIGHT_CM) * 100.0f);
  return constrain(pct, 0, 100);
}

BinLevels readAllBins() {
  BinLevels levels;

  // Read Paper bin, then pause briefly to avoid ultrasonic echo crosstalk
  levels.paperCm = readDistanceCm(PIN_US_PAPER_TRIG, PIN_US_PAPER_ECHO);
  levels.paperPct = distanceToPercent(levels.paperCm);
  delay(60);

  // Read Glass bin, then pause briefly to avoid crosstalk
  levels.glassCm = readDistanceCm(PIN_US_GLASS_TRIG, PIN_US_GLASS_ECHO);
  levels.glassPct = distanceToPercent(levels.glassCm);
  delay(60);

  // Read Plastic & Aluminium bin
  levels.plasticCm = readDistanceCm(PIN_US_PLASTIC_TRIG, PIN_US_PLASTIC_ECHO);
  levels.plasticPct = distanceToPercent(levels.plasticCm);

  return levels;
}