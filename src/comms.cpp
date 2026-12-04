#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "config.h"
#include "secrets.h"
#include "comms.h"

// Latch flags to prevent spamming Telegram every 2 seconds while a bin remains full
static bool paperAlertSent   = false;
static bool glassAlertSent   = false;
static bool plasticAlertSent = false;

// Helper function: converts spaces and newlines into URL-safe characters for HTTP GET
static String urlEncode(const String& msg) {
  String encoded = "";
  for (size_t i = 0; i < msg.length(); i++) {
    char c = msg.charAt(i);
    if (c == ' ') encoded += "%20";
    else if (c == '\n') encoded += "%0A";
    else encoded += c;
  }
  return encoded;
}

// Initializes Wi-Fi connection with a 10-second timeout (20 attempts x 500ms)
void initWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi Connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nWi-Fi Failed! Running in offline mode.");
  }
}

// Sends an HTTPS GET request to the Telegram Bot API to notify the cleaner
bool sendTelegramAlert(const String& message) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Cannot send Telegram: Wi-Fi disconnected.");
    return false;
  }

  WiFiClientSecure client;
  client.setInsecure(); // Skip SSL certificate verification for faster prototyping

  HTTPClient http;
  String url = "https://api.telegram.org/bot" + String(TELEGRAM_BOT_TOKEN) +
               "/sendMessage?chat_id=" + String(TELEGRAM_CHAT_ID) +
               "&text=" + urlEncode(message);

  http.begin(client, url);
  int httpCode = http.GET(); // Execute GET request
  http.end();                // Free resources

  if (httpCode == 200) {
    Serial.println("Telegram alert sent: " + message);
    return true;
  } else {
    Serial.printf("Telegram error, HTTP code: %d\n", httpCode);
    return false;
  }
}

// Checks if any bin exceeds Volume >= 85% OR Mass >= Max, with hysteresis to reset flags
void checkAndAlertBins(int paperPct, int glassPct, int plasticPct,
                       float paperKg, float glassKg, float plasticKg) {
  // --- 1. Paper Bin Check ---
  bool paperFull = (paperPct >= BIN_FULL_PERCENT || paperKg >= BIN_MAX_MASS_KG);
  if (paperFull && !paperAlertSent) {
    if (sendTelegramAlert("TriSort AI Alert: Paper Bin is FULL (" + String(paperPct) + "%, " + String(paperKg, 2) + "kg)")) {
      paperAlertSent = true; // Latch alert so it only sends once
    }
  } else if (paperPct < BIN_FULL_PERCENT - 10 && paperKg < BIN_MAX_MASS_KG * 0.8f) {
    paperAlertSent = false;  // Reset latch once bin is emptied below 75% vol & 80% max mass
  }

  // --- 2. Glass Bin Check ---
  bool glassFull = (glassPct >= BIN_FULL_PERCENT || glassKg >= BIN_MAX_MASS_KG);
  if (glassFull && !glassAlertSent) {
    if (sendTelegramAlert("TriSort AI Alert: Glass Bin is FULL (" + String(glassPct) + "%, " + String(glassKg, 2) + "kg)")) {
      glassAlertSent = true;
    }
  } else if (glassPct < BIN_FULL_PERCENT - 10 && glassKg < BIN_MAX_MASS_KG * 0.8f) {
    glassAlertSent = false;
  }

  // --- 3. Plastic / Can Bin Check ---
  bool plasticFull = (plasticPct >= BIN_FULL_PERCENT || plasticKg >= BIN_MAX_MASS_KG);
  if (plasticFull && !plasticAlertSent) {
    if (sendTelegramAlert("TriSort AI Alert: Plastic/Can Bin is FULL (" + String(plasticPct) + "%, " + String(plasticKg, 2) + "kg)")) {
      plasticAlertSent = true;
    }
  } else if (plasticPct < BIN_FULL_PERCENT - 10 && plasticKg < BIN_MAX_MASS_KG * 0.8f) {
    plasticAlertSent = false;
  }
}

// Sends live bin data to Firebase Realtime Database using HTTP PATCH
bool pushBinLevelsToFirebase(int paperPct, int glassPct, int plasticPct,
                             float paperKg, float glassKg, float plasticKg) {
  if (WiFi.status() != WL_CONNECTED) return false;

  WiFiClientSecure client;
  client.setInsecure(); // Skip SSL certificate verification

  HTTPClient http;
  // Target path in Firebase (match "/bins.json" and key names to your existing dashboard)
  String url = String(FIREBASE_DB_URL) + "/bins.json";

  // Build JSON payload containing both volume (%) and cumulative mass (kg)
  String json = "{\"paper\":" + String(paperPct) +
                ",\"glass\":" + String(glassPct) +
                ",\"plastic\":" + String(plasticPct) +
                ",\"paper_kg\":" + String(paperKg, 2) +
                ",\"glass_kg\":" + String(glassKg, 2) +
                ",\"plastic_kg\":" + String(plasticKg, 2) + "}";

  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  int httpCode = http.PATCH(json); // PATCH updates only these fields without erasing other keys
  http.end();                      // Free resources

  if (httpCode == 200) {
    Serial.println("Firebase updated: " + json);
    return true;
  } else {
    Serial.printf("Firebase error, HTTP code: %d\n", httpCode);
    return false;
  }
}