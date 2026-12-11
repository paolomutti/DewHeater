#include "display.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "state.h"

static Adafruit_SSD1306 display(128, 64, &Wire, -1);

void displayInit() {
  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Dew Heater");
  display.println("booting...");
  display.display();
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  char line[24];
  if (!sensorOk) {
    display.println("BME280 not found!");
    display.println("heaters OFF");
  } else {
    snprintf(line, sizeof(line), "Amb %4.1fC RH %3.0f%%", ambTempC, ambHum);
    display.println(line);
    snprintf(line, sizeof(line), "%4.0fhPa DP %4.1fC", pressureHpa, dewPointC);
    display.println(line);
  }
  snprintf(line, sizeof(line), "CH1ring %4.1fC %3d", ringTempC, dutyCh1);
  display.println(line);
  snprintf(line, sizeof(line), "CH2thrm %4.1fC %3d", ch2TempC, dutyCh2);
  display.println(line);
  display.display();
}
