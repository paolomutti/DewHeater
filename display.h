#pragma once

// 128x64 I2C OLED rendering (U8g2, SH1106/SSD1306 compatible).
// displayInit returns false if no OLED responds.
bool displayInit();
void drawScreen();
