#include "display.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "state.h"

static Adafruit_SSD1306 display(128, 64, &Wire, -1);

static void oledRawCmd(uint8_t addr, uint8_t c1, uint8_t c2) {
  Wire.beginTransmission(addr);
  Wire.write(0x00); // command stream
  Wire.write(c1);
  Wire.write(c2);
  Wire.endTransmission();
}

bool displayInit() {
  uint8_t addr = OLED_ADDRESS;
  if (!display.begin(SSD1306_SWITCHCAPVCC, addr)) {
    addr = 0x3D; // alt address
    if (!display.begin(SSD1306_SWITCHCAPVCC, addr)) return false;
  }
  delay(100);
  // force display ON and max contrast via raw commands (library member is protected)
  oledRawCmd(addr, 0x81, 0xFF); // SETCONTRAST = max
  oledRawCmd(addr, 0xA4, 0x00); // resume to RAM content (undo all-on)
  Wire.beginTransmission(addr); Wire.write(0x00); Wire.write(0xAF); Wire.endTransmission(); // DISPLAYON
  display.dim(false);
  // self-test: full-white flash so a dead panel is obvious
  display.fillRect(0, 0, 128, 64, SSD1306_WHITE);
  display.display();
  delay(200);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Dew Heater"));
  display.setCursor(0, 10);
  display.println(F("booting..."));
  display.display();
  return true;
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  if (!sensorOk) {
    display.setCursor(0, 0);
    display.println(F("BME280 not found!"));
    display.setCursor(0, 16);
    display.println(F("heaters OFF"));
  } else {
    display.setCursor(0, 0);
    display.print(F("Amb ")); display.print(ambTempC, 1);
    display.print(F("C RH ")); display.print(ambHum, 0); display.println('%');
    display.setCursor(0, 8);
    display.print(pressureHpa, 0); display.print(F("hPa DP "));
    display.print(dewPointC, 1); display.println('C');
  }
  display.setCursor(0, 32);
  display.print(F("CH1ring ")); display.print(ringTempC, 1);
  display.print(' '); display.println(dutyCh1);
  display.setCursor(0, 48);
  display.print(F("CH2thrm ")); display.print(ch2TempC, 1);
  display.print(' '); display.println(dutyCh2);
  display.display();
}
