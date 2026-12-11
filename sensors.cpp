#include "sensors.h"
#include <Wire.h>
#include <Adafruit_BME280.h>
#include "config.h"
#include "state.h"

static Adafruit_BME280 bme;

float computeDewPoint(float t, float rh) {
  // Magnus formula
  const float a = 17.62f, b = 243.12f;
  float alpha = log(rh / 100.0f) + (a * t) / (b + t);
  return (b * alpha) / (a - alpha);
}

static float readThermistorC(uint8_t pin) {
  int raw = analogRead(pin);
  if (raw < 1) raw = 1;
  if (raw > 1022) raw = 1022;
  float r = THERM_PULLUP * (float)raw / (1023.0f - (float)raw);
  float tK = 1.0f / (1.0f / T25_K + log(r / THERM_R25) / THERM_BETA);
  return tK - 273.15f;
}

bool sensorsInit() {
  if (bme.begin(BME280_I2C_ADDR)) return true;
  return bme.begin(0x77); // fallback alt address
}

void sensorsUpdate() {
  if (sensorOk) {
    ambTempC    = bme.readTemperature();
    ambHum      = bme.readHumidity();
    pressureHpa = bme.readPressure() / 100.0f;
    dewPointC   = computeDewPoint(ambTempC, ambHum);
  }
  ringTempC = readThermistorC(PIN_THERM_CH1);
  ch2TempC  = readThermistorC(PIN_THERM_CH2);
}
