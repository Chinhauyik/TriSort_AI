#ifndef COMMS_H
#define COMMS_H

#include <Arduino.h>

// Connects the ESP32 to the 2.4 GHz Wi-Fi network defined in secrets.h
void initWiFi();

// Sends a text message to the configured Telegram chat via Bot API
bool sendTelegramAlert(const String& message);

// Evaluates volume (%) and mass (kg) for all 3 bins and sends alerts if thresholds are exceeded
void checkAndAlertBins(int paperPct, int glassPct, int plasticPct,
                       float paperKg, float glassKg, float plasticKg);

// Pushes current bin volume (%) and cumulative mass (kg) to Firebase Realtime Database
bool pushBinLevelsToFirebase(int paperPct, int glassPct, int plasticPct,
                             float paperKg, float glassKg, float plasticKg);

#endif