#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>
#include "config.h"

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;

// Simple PID with conditional integration (anti-windup).
struct PID {
  float kp, ki, kd;
  float integral = 0.0f;
  float prevError = 0.0f;
  bool hasPrev = false;

  PID(float p, float i, float d) : kp(p), ki(i), kd(d) {}

  void reset() {
    integral = 0.0f;
    hasPrev = false;
  }

  float update(float setpoint, float input, float dt) {
    float error = setpoint - input;
    float derivative = hasPrev ? (error - prevError) / dt : 0.0f;
    float output = kp * error + ki * integral + kd * derivative;
    // only integrate while the output is unsaturated
    if (output > 0.0f && output < (float)PWM_MAX) {
      integral += error * dt;
    }
    prevError = error;
    hasPrev = true;
    if (output < 0.0f) output = 0.0f;
    if (output > (float)PWM_MAX) output = PWM_MAX;
    return output;
  }
};

PID pidCh1(CH1_KP, CH1_KI, CH1_KD);
PID pidCh2(CH2_KP, CH2_KI, CH2_KD);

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

uint8_t applyMinDuty(float output, uint8_t minDuty) {
  if (output <= 0.0f) return 0;
  if (output < (float)minDuty) return minDuty;
  return (uint8_t)output;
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
      ringTempC   = readThermistorC(PIN_THERM_CH1);
      ch2TempC    = readThermistorC(PIN_THERM_CH2);
      // CH1: ring held at dew point + margin
      dutyCh1 = applyMinDuty(pidCh1.update(dewPointC + DEW_MARGIN_C, ringTempC, PID_DT_S),
                             MIN_DUTY_CH1);
      // CH2: held at its own setpoint
      dutyCh2 = applyMinDuty(pidCh2.update(CH2_SETPOINT_C, ch2TempC, PID_DT_S),
                             MIN_DUTY_CH2);
    } else {
      // fail-safe: no BME280 -> both heaters off, PIDs reset
      dutyCh1 = 0;
      dutyCh2 = 0;
      pidCh1.reset();
      pidCh2.reset();
    }
    analogWrite(PIN_HEATER_CH1, dutyCh1);
    analogWrite(PIN_HEATER_CH2, dutyCh2);
  }

  if (now - lastDisplayMs >= DISPLAY_INTERVAL_MS) {
    lastDisplayMs = now;
    drawScreen();
  }
}
