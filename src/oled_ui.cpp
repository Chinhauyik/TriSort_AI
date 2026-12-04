#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "oled_ui.h"

// Create 128x64 OLED display object using hardware I2C (-1 = no dedicated reset pin)
static Adafruit_SSD1306 display(128, 64, &Wire, -1);

// Starts I2C communication and displays the initial "READY" screen
void initOLED() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

  // 0x3C is the standard I2C address for 0.96" SSD1306 OLED modules
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed! Check SDA/SCL wiring.");
    return;
  }

  showStatusScreen("TRISORT AI", "READY", "Place item in cubby");
}

// Renders a structured status message (e.g., READY, WET ITEM alert, or PAUSED)
void showStatusScreen(const char* title, const char* line1, const char* line2) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Top header bar
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(title);
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  // Main highlighted status text
  display.setTextSize(2);
  display.setCursor(0, 22);
  display.println(line1);

  // Bottom instruction or sub-message
  display.setTextSize(1);
  display.setCursor(0, 48);
  display.println(line2);

  display.display(); // Push buffer to physical OLED screen
}

// Renders the live fill percentages for Paper, Glass, and Plastic/Can bins
void showBinLevels(int paperPct, int glassPct, int plasticPct) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Header
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("BIN FILL LEVELS");
  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  // Bin percentage rows
  display.setCursor(0, 20);
  display.printf("Paper:   %d%%\n", paperPct);
  display.setCursor(0, 34);
  display.printf("Glass:   %d%%\n", glassPct);
  display.setCursor(0, 48);
  display.printf("Plastic: %d%%\n", plasticPct);

  display.display(); // Push buffer to physical OLED screen
}