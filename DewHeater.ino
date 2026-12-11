#include <Wire.h>
#include "config.h"
#include "state.h"
#include "pid.h"
#include "settings.h"
#include "sensors.h"
#include "display.h"
#include "serial_cmd.h"

// ---- Shared state definitions ----
PID pidCh1(CH1_KP, CH1_KI, CH1_KD);
PID pidCh2(CH2_KP, CH2_KI, CH2_KD);

float dewMarginC = DEW_MARGIN_C;
float ch2SetpointC = CH2_SETPOINT_C;
uint8_t minDutyCh1 = MIN_DUTY_CH1;
uint8_t minDutyCh2 = MIN_DUTY_CH2;

float ambTempC = NAN, ambHum = NAN, pressureHpa = NAN, dewPointC = NAN;
float ringTempC = NAN, ch2TempC = NAN;
uint8_t dutyCh1 = 0, dutyCh2 = 0;
bool sensorOk = false;

static unsigned long lastSensorMs = 0, lastDisplayMs = 0;

static uint8_t applyMinDuty(float output, uint8_t minDuty) {
  if (output <= 0.0f) return 0;
  if (output < (float)minDuty) return minDuty;
  return (uint8_t)output;
}

void setup() {
  pinMode(PIN_HEATER_CH1, OUTPUT);
  pinMode(PIN_HEATER_CH2, OUTPUT);
  analogWrite(PIN_HEATER_CH1, 0); // both heaters off at boot
  analogWrite(PIN_HEATER_CH2, 0);

  serialInit();
  Serial.println(F("boot: serial OK (use 115200 baud)"));

  Wire.begin();
  Wire.setClock(400000);
  Serial.println(F("boot: i2c up"));

  bool oledOk = displayInit();
  Serial.println(oledOk ? F("boot: OLED OK") : F("boot: OLED NOT found"));

  sensorOk = sensorsInit();

  // Startup info over serial
  Serial.println(F("=== Dew Heater (Nano v3) ==="));
  Serial.println(loadSettings() ? F("EEPROM: saved settings loaded")
                              : F("EEPROM: none found, using config.h defaults"));
  Serial.print(F("BME280 @0x")); Serial.print(BME280_I2C_ADDR, HEX);
  Serial.println(sensorOk ? F(" OK") : F(" NOT FOUND (heaters will stay OFF)"));
  Serial.println(F("OLED 128x64 @0x3C, CH1 PWM=D9 ring-therm=A1, CH2 PWM=D10 therm=A0"));
  Serial.println(F("Type 'help' for commands."));
  printParams();
}

void loop() {
  unsigned long now = millis();

  handleSerial();

  if (now - lastSensorMs >= SENSOR_INTERVAL_MS) {
    lastSensorMs = now;
    sensorsUpdate();
    if (sensorOk) {
      // CH1: ring held at dew point + margin
      dutyCh1 = applyMinDuty(pidCh1.update(dewPointC + dewMarginC, ringTempC, PID_DT_S, PWM_MAX),
                             minDutyCh1);
      // CH2: held at its own setpoint
      dutyCh2 = applyMinDuty(pidCh2.update(ch2SetpointC, ch2TempC, PID_DT_S, PWM_MAX),
                             minDutyCh2);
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
