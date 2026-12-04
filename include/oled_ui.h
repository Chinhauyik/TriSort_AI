#ifndef OLED_UI_H
#define OLED_UI_H

// Initializes the I2C bus and 128x64 SSD1306 OLED display
void initOLED();

// Displays a 3-section status screen (header title, large status text, bottom hint)
void showStatusScreen(const char* title, const char* line1, const char* line2);

// Displays live fill percentages (%) for all three recycling bins
void showBinLevels(int paperPct, int glassPct, int plasticPct);

#endif