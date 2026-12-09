/**
 * @file oled_ui.h
 * @brief OLED display UI function declarations for the TriSort AI kiosk (PCB header H8).
 */
#ifndef OLED_UI_H
#define OLED_UI_H

/**
 * @brief Initializes the I2C bus (using PIN_OLED_SDA and PIN_OLED_SCL)
 *        and the 0.91-inch (128x32) SSD1306 OLED display.
 */
void initOLED();

/**
 * @brief Displays a 3-section status screen (header title, main status line, bottom hint).
 * @param title Top header text.
 * @param line1 Primary status message.
 * @param line2 Secondary instruction or hint at the bottom.
 */
void showStatusScreen(const char* title, const char* line1, const char* line2);

/**
 * @brief Displays live fill percentages (%), cumulative mass (kg), and item counters
 *        for all three recycling bins on the 128x32 screen.
 * @param paperPct    Paper bin fill percentage (0-100).
 * @param glassPct    Glass bin fill percentage (0-100).
 * @param plasticPct  Plastic & Aluminium bin fill percentage (0-100).
 * @param mass1Kg     Cumulative Paper mass in kilograms.
 * @param mass2Kg     Cumulative Glass mass in kilograms.
 * @param mass3Kg     Cumulative Plastic & Aluminium mass in kilograms.
 * @param totalSorted Total count of successfully sorted items.
 * @param wetRejected Total count of liquid/contaminated items rejected.
 */
void showBinLevels(
  int paperPct, int glassPct, int plasticPct,
  float mass1Kg, float mass2Kg, float mass3Kg,
  int totalSorted, int wetRejected
);

#endif // OLED_UI_H