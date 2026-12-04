/**
 * @file comms.cpp
 * @brief Implementation of Wi-Fi initialization, Telegram Bot alerts, and Firebase RTDB PATCH sync.
 */
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "comms.h"
#include "secrets.h" // Contains Wi-Fi, Telegram, and Firebase credentials (excluded from Git)

// Compatibility fallback: supports both TELEGRAM_BOT_TOKEN and BOT_TOKEN in secrets.h
#ifndef BOT_TOKEN
  #ifdef TELEGRAM_BOT_TOKEN
    #define BOT_TOKEN TELEGRAM_BOT_TOKEN
  #endif
#endif

#ifndef CHAT_ID
  #ifdef TELEGRAM_CHAT_ID
    #define CHAT_ID TELEGRAM_CHAT_ID
  #endif
#endif

/**
 * @brief Ensures a base URL string does not end with a trailing slash.
 */
static String trimTrailingSlash(const char* rawUrl) {
  String url = String(rawUrl);
  while (url.endsWith("/")) {
    url.remove(url.length() - 1);
  }
  return url;
}

void initWiFi() {
  WiFi.mode(WIFI_STA); // Station mode (connect to existing router/hotspot)
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");

  // Wait up to 15 seconds (30 attempts x 500ms) so the kiosk still boots if Wi-Fi is down
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nWiFi failed. Running in offline mode.");
  }
}

void sendTelegramAlert(const String& message) {
  // Skip network call if ESP32 is offline
  if (WiFi.status() != WL_CONNECTED) return;

  // Use TLS client without root CA verification to save ESP32 RAM
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = "https://api.telegram.org/bot" + String(BOT_TOKEN) + "/sendMessage";

  // Send JSON via HTTP POST so spaces, %, and symbols never break query parameters
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/json");

    String escapedMsg = message;
    escapedMsg.replace("\\", "\\\\");
    escapedMsg.replace("\"", "\\\"");
    escapedMsg.replace("\n", "\\n");

    String payload = "{\"chat_id\":\"" + String(CHAT_ID) + "\",\"text\":\"" + escapedMsg + "\"}";
    int code = http.POST(payload);
    Serial.printf("Telegram POST status: %d\n", code);
    http.end(); // Free connection resources
  }
}

void updateFirebase(
  int bin1Pct, int bin2Pct, int bin3Pct,
  float mass1Kg, float mass2Kg, float mass3Kg,
  int totalSorted, int wetRejected,
  bool doorOpen
) {
  // Skip network call if ESP32 is offline
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  // Safely build "/.json" endpoint even if FIREBASE_DB_URL has a trailing slash
  String dbEndpoint = trimTrailingSlash(FIREBASE_DB_URL) + "/.json";

  HTTPClient http;
  if (http.begin(client, dbEndpoint)) {
    http.addHeader("Content-Type", "application/json");

    // Build JSON payload matching the Firebase tree structure used by index.html
    String payload = "{";
    payload += "\"bins\":{\"bin1\":" + String(bin1Pct) + ",\"bin2\":" + String(bin2Pct) + ",\"bin3\":" + String(bin3Pct) + "},";
    payload += "\"mass\":{\"bin1\":" + String(mass1Kg, 2) + ",\"bin2\":" + String(mass2Kg, 2) + ",\"bin3\":" + String(mass3Kg, 2) + "},";
    payload += "\"stats\":{\"total_sorted\":" + String(totalSorted) + ",\"wet_rejected\":" + String(wetRejected) + "},";
    payload += "\"status\":{\"door_open\":" + String(doorOpen ? "true" : "false") + "}";
    payload += "}";

    // HTTP PATCH updates only the specified nodes without erasing other database data
    int code = http.PATCH(payload);
    Serial.printf("Firebase PATCH status: %d\n", code);
    http.end(); // Free connection resources
  }
}