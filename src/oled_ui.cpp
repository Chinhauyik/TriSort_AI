/**
 * @file oled_ui.cpp
 * @brief 0.91-inch (128x32) SSD1306 I2C OLED display UI for TriSort AI.
 */
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"
#include "oled_ui.h"

// Default 0.91" OLED specs (can be overridden in config.h if needed)
#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH   128
#endif

#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT  32
#endif

#ifndef OLED_ADDR
#define OLED_ADDR      0x3C
#endif

#define OLED_RESET     -1  // Shared reset (no dedicated RST pin on 4-pin I2C module)

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
static bool oledReady = false;

void initOLED() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[OLED] SSD1306 init failed (check SDA=D21, SCL=D22, addr=0x3C).");
    oledReady = false;
    return;
  }

  oledReady = true;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);  // Prevent long lines from overlapping other rows
  display.display();
  Serial.println("[OLED] 0.91\" 128x32 display initialized.");
}

void showStatusScreen(const char* title, const char* line1, const char* line2) {
  if (!oledReady) return;

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  // Top header + thin divider (y = 0..10)
  display.setCursor(0, 0);
  display.print(title ? title : "");
  display.drawFastHLine(0, 10, SCREEN_WIDTH, SSD1306_WHITE);

  // Middle primary status (y = 13..20)
  display.setCursor(0, 13);
  display.print(line1 ? line1 : "");

  // Bottom hint / secondary info (y = 23..30)
  display.setCursor(0, 23);
  display.print(line2 ? line2 : "");

  display.display();
}

void showBinLevels(
  int paperPct, int glassPct, int plasticPct,
  float mass1Kg, float mass2Kg, float mass3Kg,
  int totalSorted, int wetRejected
) {
  if (!oledReady) return;

  bool anyFull = (paperPct   >= BIN_FULL_PERCENT) ||
                 (glassPct   >= BIN_FULL_PERCENT) ||
                 (plasticPct >= BIN_FULL_PERCENT) ||
                 (mass1Kg    >= BIN_MAX_MASS_KG)  ||
                 (mass2Kg    >= BIN_MAX_MASS_KG)  ||
                 (mass3Kg    >= BIN_MAX_MASS_KG);

  char row1[24];
  char row2[24];
  char row3[24];

  // Compact 3-row layout (max 21 chars/row at 6px/char = 126px <= 128px)
  // PP = Paper, GL = Glass, PL = Plastic/Alu | OK = Sorted, RJ = Wet-Rejected
  snprintf(row1, sizeof(row1), "PP:%3d%% %4.1fkg OK:%-3d",
           constrain(paperPct, 0, 100), mass1Kg, totalSorted);
  snprintf(row2, sizeof(row2), "GL:%3d%% %4.1fkg RJ:%-3d",
           constrain(glassPct, 0, 100), mass2Kg, wetRejected);
  snprintf(row3, sizeof(row3), "PL:%3d%% %4.1fkg %s",
           constrain(plasticPct, 0, 100), mass3Kg, anyFull ? "FULL!" : "READY");

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print(row1);

  display.setCursor(0, 11);
  display.print(row2);

  display.setCursor(0, 22);
  display.print(row3);

  display.display();
}