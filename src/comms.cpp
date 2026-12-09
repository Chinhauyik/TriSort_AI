/**
 * @file comms.cpp
 * @brief Implementation of Wi-Fi initialization, Telegram Bot alerts, and Firebase RTDB PATCH sync.
 */
#include <Arduino.h>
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

static const uint16_t HTTP_TIMEOUT_MS         = 5000;
static const int32_t  HTTP_CONNECT_TIMEOUT_MS = 4000;
static const unsigned long WIFI_RETRY_MS      = 30000;

static unsigned long lastWifiRetryMs = 0;

/**
 * @brief Ensures a base URL string does not end with a trailing slash.
 */
static String trimTrailingSlash(const char* rawUrl) {
  String url = String(rawUrl);
  url.trim();
  while (url.endsWith("/")) {
    url.remove(url.length() - 1);
  }
  return url;
}

/**
 * @brief Guards against NaN/Inf floats that would produce invalid JSON in Firebase.
 */
static float safeFloat(float val) {
  return (isnan(val) || isinf(val)) ? 0.0f : val;
}

/**
 * @brief Triggers a non-blocking Wi-Fi reconnect attempt at most once every 30 seconds.
 */
static bool isWifiReady() {
  if (WiFi.status() == WL_CONNECTED) return true;

  unsigned long now = millis();
  if (now - lastWifiRetryMs >= WIFI_RETRY_MS) {
    lastWifiRetryMs = now;
    Serial.println("[WiFi] Disconnected — attempting background reconnect...");
    WiFi.reconnect();
  }
  return false;
}

void initWiFi() {
  if (String(WIFI_SSID).startsWith("YOUR_")) {
    Serial.println("[WiFi] Placeholder credentials in secrets.h — running in offline mode.");
    return;
  }

  WiFi.mode(WIFI_STA);        // Station mode (connect to existing 2.4 GHz router/hotspot)
  WiFi.persistent(false);     // Avoid unnecessary flash wear
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[WiFi] Connecting");

  // Wait up to 15 seconds (30 attempts x 500ms) so the kiosk still boots if Wi-Fi is down
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Connected! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\n[WiFi] Connection failed. Running in offline mode.");
    lastWifiRetryMs = millis();
  }
}

void sendTelegramAlert(const String& message) {
  if (!isWifiReady()) return;

  String token = String(BOT_TOKEN);
  String chat  = String(CHAT_ID);
  if (token.startsWith("YOUR_") || chat.startsWith("YOUR_")) {
    Serial.println("[Telegram] Skipped — update credentials in include/secrets.h.");
    return;
  }

  // Use TLS client without root CA verification to save ESP32 RAM
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);

  String url = "https://api.telegram.org/bot" + token + "/sendMessage";

  // Send JSON via HTTP POST so spaces, %, and symbols never break query parameters
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/json");

    String escapedMsg = message;
    escapedMsg.replace("\\", "\\\\");
    escapedMsg.replace("\"", "\\\"");
    escapedMsg.replace("\r", "");
    escapedMsg.replace("\t", " ");
    escapedMsg.replace("\n", "\\n");

    String payload = "{\"chat_id\":\"" + chat + "\",\"text\":\"" + escapedMsg + "\"}";
    int code = http.POST(payload);

    if (code > 0) {
      Serial.printf("[Telegram] POST status: %d\n", code);
    } else {
      Serial.printf("[Telegram] POST failed (%d): %s\n", code, http.errorToString(code).c_str());
    }
    http.end();
  } else {
    Serial.println("[Telegram] Unable to initialize HTTPS connection.");
  }
}

void updateFirebase(
  int bin1Pct, int bin2Pct, int bin3Pct,
  float mass1Kg, float mass2Kg, float mass3Kg,
  int totalSorted, int wetRejected,
  bool doorOpen
) {
  if (!isWifiReady()) return;

  String baseUrl = trimTrailingSlash(FIREBASE_DB_URL);
  if (baseUrl.indexOf("your-project-id") != -1 || baseUrl.length() == 0) {
    Serial.println("[Firebase] Skipped — update FIREBASE_DB_URL in include/secrets.h.");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();

  String dbEndpoint = baseUrl + "/.json";

  HTTPClient http;
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);

  if (http.begin(client, dbEndpoint)) {
    http.addHeader("Content-Type", "application/json");

    // Build JSON payload matching the exact Firebase tree structure used by index.html
    String payload = "{";
    payload += "\"bins\":{\"bin1\":" + String(constrain(bin1Pct, 0, 100)) +
               ",\"bin2\":" + String(constrain(bin2Pct, 0, 100)) +
               ",\"bin3\":" + String(constrain(bin3Pct, 0, 100)) + "},";
    payload += "\"mass\":{\"bin1\":" + String(safeFloat(mass1Kg), 2) +
               ",\"bin2\":" + String(safeFloat(mass2Kg), 2) +
               ",\"bin3\":" + String(safeFloat(mass3Kg), 2) + "},";
    payload += "\"stats\":{\"total_sorted\":" + String(totalSorted) +
               ",\"wet_rejected\":" + String(wetRejected) + "},";
    payload += "\"status\":{\"door_open\":" + String(doorOpen ? "true" : "false") + "}";
    payload += "}";

    // HTTP PATCH updates only the specified nodes without erasing other database data
    int code = http.PATCH(payload);

    if (code > 0) {
      Serial.printf("[Firebase] PATCH status: %d\n", code);
    } else {
      Serial.printf("[Firebase] PATCH failed (%d): %s\n", code, http.errorToString(code).c_str());
    }
    http.end();
  } else {
    Serial.println("[Firebase] Unable to initialize HTTPS connection.");
  }
}