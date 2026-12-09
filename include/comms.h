/**
 * @file comms.h
 * @brief Network communication declarations for Wi-Fi, Telegram Bot API, and Firebase RTDB.
 */
#ifndef COMMS_H
#define COMMS_H

#include <Arduino.h>

/**
 * @brief Connects the ESP32 to the configured 2.4 GHz Wi-Fi network with a 15-second timeout.
 */
void initWiFi();

/**
 * @brief Sends a plain-text notification to the configured Telegram chat via Bot API.
 * @param message Plain-text message string (JSON-escaped automatically in comms.cpp).
 */
void sendTelegramAlert(const String& message);

/**
 * @brief Pushes live bin levels, cumulative mass, impact stats, and door status to Firebase RTDB.
 * @param bin1Pct     Paper bin fill percentage (0-100).
 * @param bin2Pct     Glass bin fill percentage (0-100).
 * @param bin3Pct     Plastic & Aluminium bin fill percentage (0-100).
 * @param mass1Kg     Cumulative Paper mass in kilograms.
 * @param mass2Kg     Cumulative Glass mass in kilograms.
 * @param mass3Kg     Cumulative Plastic & Aluminium mass in kilograms.
 * @param totalSorted Total count of successfully sorted items.
 * @param wetRejected Total count of contaminated/liquid-rejected items.
 * @param doorOpen    True if the rear service door safety interlock is open.
 */
void updateFirebase(
  int bin1Pct, int bin2Pct, int bin3Pct,
  float mass1Kg, float mass2Kg, float mass3Kg,
  int totalSorted, int wetRejected,
  bool doorOpen
);

#endif // COMMS_H