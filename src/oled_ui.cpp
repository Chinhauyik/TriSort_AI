/**
 * @file oled_ui.cpp
 * @brief OLED display UI implementation for the TriSort AI kiosk (0.91" 128x32).
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "oled_ui.h"

// ============================================================================
// OLED HARDWARE CONSTANTS
// ============================================================================
#define SCREEN_WIDTH  128   // OLED display width in pixels
#define SCREEN_HEIGHT 32    // OLED display height in pixels (0.91" OLED)
#define OLED_ADDR     0x3C  // Standard I2C address for SSD1306 OLED

// Local display instance (static keeps it private to this file)
static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void initOLED() {
  // Initialize I2C bus using pins defined in config.h
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed!");
    return;
  }

  // Show boot splash screen
  showStatusScreen("TriSort AI", "Booting...", "Connecting Wi-Fi");
}

void showStatusScreen(const char* title, const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // Top header
  display.setCursor(0, 0);
  display.println(title);
  display.drawLine(0, 9, 128, 9, SSD1306_WHITE);

  // Main status line
  display.setCursor(0, 12);
  display.println(line1);

  // Bottom hint / instruction
  display.setCursor(0, 22);
  display.println(line2);

  display.display();
}

void showBinLevels(
  int paperPct, int glassPct, int plasticPct,
  float mass1Kg, float mass2Kg, float mass3Kg,
  int totalSorted, int wetRejected
) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  // Live fill levels and cumulative mass (4 rows x 8px = 32px)
  display.setCursor(0, 0);
  display.printf("Paper: %3d%% %.2fkg", paperPct, mass1Kg);

  display.setCursor(0, 8);
  display.printf("Glass: %3d%% %.2fkg", glassPct, mass2Kg);

  display.setCursor(0, 16);
  display.printf("Plast: %3d%% %.2fkg", plasticPct, mass3Kg);

  // Daily impact stats
  display.setCursor(0, 24);
  display.printf("Sorted:%d  Rej:%d", totalSorted, wetRejected);

  display.display();
}