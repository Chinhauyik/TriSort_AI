#include <Arduino.h>
#include "config.h"
#include "ultrasonic.h"

// Sets up pin modes for all three HC-SR04 ultrasonic sensors
void initUltrasonic() {
  pinMode(PIN_US_PAPER_TRIG, OUTPUT);
  pinMode(PIN_US_PAPER_ECHO, INPUT);

  pinMode(PIN_US_GLASS_TRIG, OUTPUT);
  pinMode(PIN_US_GLASS_ECHO, INPUT);

  pinMode(PIN_US_PLASTIC_TRIG, OUTPUT);
  pinMode(PIN_US_PLASTIC_ECHO, INPUT);
}

// Sends a 10-microsecond trigger pulse and calculates distance from echo duration
float readDistanceCm(int trigPin, int echoPin) {
  // Ensure trigger pin starts LOW for a clean pulse
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // Send 10us HIGH pulse to fire the ultrasonic burst
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Measure echo pulse duration (timeout = 30,000us ≈ 5 meters max)
  long duration = pulseIn(echoPin, HIGH, 30000);

  // If no echo received (timeout), assume the bin is empty
  if (duration == 0) {
    return BIN_HEIGHT_CM;
  }

  // Speed of sound = 0.0343 cm/us; divide by 2 for round-trip distance
  return (duration * 0.0343f) / 2.0f;
}

// Maps distance (cm) to fill percentage (0% = empty at BIN_HEIGHT_CM, 100% = full at 0 cm)
int distanceToPercent(float distanceCm) {
  float clamped = constrain(distanceCm, 0.0f, BIN_HEIGHT_CM);
  float pct = ((BIN_HEIGHT_CM - clamped) / BIN_HEIGHT_CM) * 100.0f;
  return (int)round(pct);
}

// Reads all 3 bins one by one with 40ms gaps to prevent acoustic interference (crosstalk)
BinLevels readAllBins() {
  BinLevels data;

  data.paperCm = readDistanceCm(PIN_US_PAPER_TRIG, PIN_US_PAPER_ECHO);
  delay(40); // Wait for Paper echo to dissipate

  data.glassCm = readDistanceCm(PIN_US_GLASS_TRIG, PIN_US_GLASS_ECHO);
  delay(40); // Wait for Glass echo to dissipate

  data.plasticCm = readDistanceCm(PIN_US_PLASTIC_TRIG, PIN_US_PLASTIC_ECHO);

  // Convert raw distances to fill percentages
  data.paperPct   = distanceToPercent(data.paperCm);
  data.glassPct   = distanceToPercent(data.glassCm);
  data.plasticPct = distanceToPercent(data.plasticCm);

  return data;
}