#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BMP280.h>
#include "config.h"

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BMP280 bmp;

float tempC = NAN, humidity = NAN, pressureHpa = NAN, dewPointC = NAN;
uint8_t duty = 0;
bool sensorOk = false;
unsigned long lastSensorMs = 0;
unsigned long lastDisplayMs = 0;

float computeDewPoint(float t, float rh) {
  // Magnus formula
  const float a = 17.62f;
  const float b = 243.12f;
  float alpha = log(rh / 100.0f) + (a * t) / (b + t);
  return (b * alpha) / (a - alpha);
}

uint8_t computeDuty(float t, float dp) {
  float error = (dp + DEW_MARGIN_C) - t;
  if (error <= 0.0f) return 0;
  float d = error * KP_PER_DEGREE;
  if (d < MIN_DUTY) d = MIN_DUTY;
  if (d > PWM_MAX) d = PWM_MAX;
  return (uint8_t)d;
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  if (!sensorOk) {
    display.println("BMP280 not found!");
    display.println("Check wiring/I2C addr");
  } else {
    char line[24];
    snprintf(line, sizeof(line), "T  %5.1f C", tempC);      display.println(line);
    snprintf(line, sizeof(line), "RH %5.1f %%", humidity);  display.println(line);
    snprintf(line, sizeof(line), "DP %5.1f C", dewPointC);    display.println(line);
    snprintf(line, sizeof(line), "P  %4.0f hPa", pressureHpa); display.println(line);
    const char *state = duty == 0 ? "OFF" : (duty >= PWM_MAX ? "MAX" : "ON ");
    snprintf(line, sizeof(line), "Heat %3d/255 %s", duty, state);
    display.println(line);
  }
  display.display();
}

void setup() {
  pinMode(PIN_HEATER_PWM, OUTPUT);
  analogWrite(PIN_HEATER_PWM, 0); // heater off at boot

  Wire.begin();
  Wire.setClock(400000); // fast I2C

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Dew Heater");
  display.println("booting...");
  display.display();

  sensorOk = bmp.begin(BMP280_ADDRESS);
  if (!sensorOk) sensorOk = bmp.begin(0x77); // fallback alt address
}

void loop() {
  unsigned long now = millis();

  if (sensorOk && now - lastSensorMs >= SENSOR_INTERVAL_MS) {
    lastSensorMs = now;
    tempC       = bmp.readTemperature();
    humidity    = bmp.readHumidity();
    pressureHpa = bmp.readPressure() / 100.0f;
    dewPointC   = computeDewPoint(tempC, humidity);
    duty        = computeDuty(tempC, dewPointC);
    analogWrite(PIN_HEATER_PWM, duty);
  }

  if (now - lastDisplayMs >= DISPLAY_INTERVAL_MS) {
    lastDisplayMs = now;
    drawScreen();
  }
}
