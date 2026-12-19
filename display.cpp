#include "display.h"
#include <Wire.h>
#include <U8g2lib.h>
#include "config.h"
#include "state.h"

// SH1106 driver also works on most SSD1306 128x64 modules.
// Page-buffer mode (_1_) keeps RAM low: only 128 bytes for the buffer.
static U8G2_SH1106_128X64_NONAME_1_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

static void putStr(uint8_t row, const char *s) {
  oled.setCursor(0, row * 10 + 8);
  oled.print(s);
}

static void putFloat(uint8_t row, const char *label, float v, uint8_t decimals) {
  char buf[12];
  dtostrf(v, 0, decimals, buf);
  oled.setCursor(0, row * 10 + 8);
  oled.print(label);
  oled.print(buf);
}

static void drawContent() {
  if (!sensorOk) {
    putStr(0, "BME280 not found!");
    putStr(2, "heaters OFF");
  } else {
    putFloat(0, "Amb ", ambTempC, 1);
    oled.print('C');
    char rh[8];
    dtostrf(ambHum, 0, 0, rh);
    oled.print(" RH "); oled.print(rh); oled.print('%');
    oled.setCursor(0, 18);
    char p[8];
    dtostrf(pressureHpa, 0, 0, p);
    oled.print(p); oled.print("hPa DP ");
    char dp[8];
    dtostrf(dewPointC, 0, 1, dp);
    oled.print(dp); oled.print('C');
  }
  putFloat(3, "CH1ring ", ringTempC, 1);
  oled.print(' '); oled.print(dutyCh1);
  oled.print(manualCh1 ? " M" : " A");
  putFloat(4, "CH2thrm ", ch2TempC, 1);
  oled.print(' '); oled.print(dutyCh2);
  oled.print(manualCh2 ? " M" : " A");
}

bool displayInit() {
  Wire.beginTransmission(OLED_ADDRESS);
  if (Wire.endTransmission() != 0) {
    oled.setI2CAddress(0x3D * 2); // alt address
  }
  Serial.print(F("s1a "));
  if (!oled.begin()) return false;
  Serial.print(F("s1b "));
  oled.setFont(u8g2_font_6x10_tr);
  oled.setContrast(0xFF); // max, in case the panel boots dim
  // self-test: full-white flash so a dead panel is obvious
  oled.firstPage();
  do { oled.drawBox(0, 0, 128, 64); } while (oled.nextPage());
  Serial.print(F("s1c "));
  delay(200);
  oled.firstPage();
  do {
    oled.setCursor(0, 18);
    oled.print(F("Dew Heater"));
    oled.setCursor(0, 32);
    oled.print(F("booting..."));
  } while (oled.nextPage());
  Serial.print(F("s1d "));
  return true;
}

void drawScreen() {
  oled.firstPage();
  do { drawContent(); } while (oled.nextPage());
}
