#include <Wire.h>
#include <avr/io.h>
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
uint8_t minDutyCh1 = MIN_DUTY_CH1;
uint8_t minDutyCh2 = MIN_DUTY_CH2;

float ambTempC = NAN, ambHum = NAN, pressureHpa = NAN, dewPointC = NAN;
float ringTempC = NAN, ch2TempC = NAN;
uint8_t dutyCh1 = 0, dutyCh2 = 0;
bool manualCh1 = false, manualCh2 = false;
bool sensorOk = false;

static unsigned long lastSensorMs = 0, lastDisplayMs = 0, lastBlinkMs = 0;
static bool ledState = false;

static uint8_t applyMinDuty(float output, uint8_t minDuty) {
  if (output <= 0.0f) return 0;
  if (output < (float)minDuty) return minDuty;
  return (uint8_t)output;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH); // solid = setup() in progress
  pinMode(PIN_MODE_CH1, INPUT_PULLUP); // mode switches: open = auto, to GND = manual
  pinMode(PIN_MODE_CH2, INPUT_PULLUP);
  pinMode(PIN_HEATER_CH1, OUTPUT);
  pinMode(PIN_HEATER_CH2, OUTPUT);
  analogWrite(PIN_HEATER_CH1, 0); // both heaters off at boot
  analogWrite(PIN_HEATER_CH2, 0);

  serialInit();
  Serial.print(F("s0 "));

  // Reset cause: print the full banner only on a cold power-on reset,
  // so a reset loop does not spam the serial monitor.
  uint8_t mcusr = MCUSR;
  MCUSR = 0; // clear flags for next reset
  bool coldBoot = mcusr & (1 << PORF);
  if (!coldBoot) {
    Serial.print(F("boot: warm reset, MCUSR=0x"));
    Serial.println(mcusr, HEX);
  } else {
    Serial.println(F("=== Dew Heater (Nano v3), cold boot ==="));
  }

  Wire.begin();
  Wire.setClock(100000); // conservative bus speed for mixed modules
  Serial.print(F("s1 "));

  bool oledOk = displayInit();
  Serial.print(F("s2 "));
  if (coldBoot || oledOk) {
    Serial.println(oledOk ? F("boot: OLED OK") : F("boot: OLED NOT found"));
  }

  sensorOk = sensorsInit();
  Serial.println(F("s3"));
  digitalWrite(LED_BUILTIN, LOW); // setup done, loop() heartbeat takes over

  if (coldBoot) {
    Serial.println(loadSettings() ? F("EEPROM: saved settings loaded")
                                : F("EEPROM: none found, using config.h defaults"));
    Serial.print(F("BME280 @0x")); Serial.print(BME280_I2C_ADDR, HEX);
    Serial.println(sensorOk ? F(" OK") : F(" NOT FOUND (heaters will stay OFF)"));
    Serial.println(F("Type 'help' for commands."));
    printParams();
  } else {
    Serial.print(F("BME280 "));
    Serial.println(sensorOk ? F("OK") : F("FAIL"));
  }
}

void loop() {
  unsigned long now = millis();

  // heartbeat: if this stops blinking before a reset, loop() crashed
  if (now - lastBlinkMs >= 500) {
    lastBlinkMs = now;
    ledState = !ledState;
    digitalWrite(LED_BUILTIN, ledState);
  }

  handleSerial();

  if (now - lastSensorMs >= SENSOR_INTERVAL_MS) {
    lastSensorMs = now;
    sensorsUpdate();
    manualCh1 = digitalRead(PIN_MODE_CH1) == LOW;
    manualCh2 = digitalRead(PIN_MODE_CH2) == LOW;
    if (sensorOk) {
      if (manualCh1) { // manual: potentiometer sets duty, PID reset to avoid windup
        dutyCh1 = analogRead(PIN_POT_CH1) >> 2;
        pidCh1.reset();
      } else {         // auto: ring held at dew point + margin
        dutyCh1 = applyMinDuty(pidCh1.update(dewPointC + dewMarginC, ringTempC, PID_DT_S, PWM_MAX),
                               minDutyCh1);
      }
      if (manualCh2) {
        dutyCh2 = analogRead(PIN_POT_CH2) >> 2;
        pidCh2.reset();
      } else {
        dutyCh2 = applyMinDuty(pidCh2.update(dewPointC + dewMarginC, ch2TempC, PID_DT_S, PWM_MAX),
                               minDutyCh2);
      }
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
