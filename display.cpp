#include "display.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "state.h"

static Adafruit_SSD1306 display(128, 64, &Wire, -1);

bool displayInit() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3D)) return false; // alt address
  }
  display.dim(false); // apply begin()'s contrast (0xCF for 128x64)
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
