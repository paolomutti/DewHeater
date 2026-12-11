#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>
#include "config.h"

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;

float ambTempC = NAN, ambHum = NAN, pressureHpa = NAN, dewPointC = NAN;
float ringTempC = NAN, ch2TempC = NAN;
uint8_t dutyCh1 = 0, dutyCh2 = 0;
bool sensorOk = false;
unsigned long lastSensorMs = 0, lastDisplayMs = 0;

float computeDewPoint(float t, float rh) {
  // Magnus formula
  const float a = 17.62f, b = 243.12f;
  float alpha = log(rh / 100.0f) + (a * t) / (b + t);
  return (b * alpha) / (a - alpha);
}

float readThermistorC(uint8_t pin) {
  int raw = analogRead(pin);
  if (raw < 1) raw = 1;
  if (raw > 1022) raw = 1022;
  float r = THERM_PULLUP * (float)raw / (1023.0f - (float)raw);
  float tK = 1.0f / (1.0f / T25_K + log(r / THERM_R25) / THERM_BETA);
  return tK - 273.15f;
}

uint8_t proportionalDuty(float error, float kp, uint8_t minDuty) {
  if (error <= 0.0f) return 0;
  float d = error * kp;
  if (d < minDuty) d = minDuty;
  if (d > PWM_MAX) d = PWM_MAX;
  return (uint8_t)d;
}

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  char line[24];
  if (!sensorOk) {
    display.println("BME280 not found!");
    display.println("Check wiring/I2C");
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

void setup() {
  pinMode(PIN_HEATER_CH1, OUTPUT);
  pinMode(PIN_HEATER_CH2, OUTPUT);
  analogWrite(PIN_HEATER_CH1, 0); // both heaters off at boot
  analogWrite(PIN_HEATER_CH2, 0);

  Wire.begin();
  Wire.setClock(400000);

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Dew Heater");
  display.println("booting...");
  display.display();

  sensorOk = bme.begin(BME280_ADDRESS);
  if (!sensorOk) sensorOk = bme.begin(0x77); // fallback alt address
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorMs >= SENSOR_INTERVAL_MS) {
    lastSensorMs = now;
    if (sensorOk) {
      ambTempC    = bme.readTemperature();
      ambHum      = bme.readHumidity();
      pressureHpa = bme.readPressure() / 100.0f;
      dewPointC   = computeDewPoint(ambTempC, ambHum);
    }
    ringTempC = readThermistorC(PIN_THERM_CH1);
    ch2TempC  = readThermistorC(PIN_THERM_CH2);
  }

  // CH1: dew-point control using the ring's own temperature sensor.
  // Without the BME280 there is no dew point, so the ring stays off (safe).
  if (sensorOk) {
    dutyCh1 = proportionalDuty((dewPointC + DEW_MARGIN_C) - ringTempC,
                              KP_CH1, MIN_DUTY_CH1);
  } else {
    dutyCh1 = 0;
  }
  analogWrite(PIN_HEATER_CH1, dutyCh1);

  // CH2: thermistor setpoint control, independent of the BME280
  dutyCh2 = proportionalDuty(CH2_SETPOINT_C - ch2TempC, KP_CH2, MIN_DUTY_CH2);
  analogWrite(PIN_HEATER_CH2, dutyCh2);

  if (now - lastDisplayMs >= DISPLAY_INTERVAL_MS) {
    lastDisplayMs = now;
    drawScreen();
  }
}
