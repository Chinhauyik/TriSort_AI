#ifndef ULTRASONIC_H
#define ULTRASONIC_H

// Data structure holding raw distances (cm) and calculated fill percentages (%)
struct BinLevels {
  float paperCm;
  float glassCm;
  float plasticCm;
  int paperPct;
  int glassPct;
  int plasticPct;
};

// Configures Trigger (OUTPUT) and Echo (INPUT) pins for all 3 HC-SR04 sensors
void initUltrasonic();

// Triggers a single HC-SR04 sensor and returns the measured distance in cm
float readDistanceCm(int trigPin, int echoPin);

// Converts a distance reading (cm) into a 0-100% bin fill level
int distanceToPercent(float distanceCm);

// Reads all 3 ultrasonic sensors sequentially with anti-crosstalk delays
BinLevels readAllBins();

#endif