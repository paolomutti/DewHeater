#pragma once

#include <Arduino.h>
#include "pid.h"

// Shared runtime state (defined in DewHeater.ino)

extern PID pidCh1;
extern PID pidCh2;

// Runtime-tunable parameters (defaults from config.h, EEPROM-overridable)
extern float dewMarginC;
extern uint8_t minDutyCh1;
extern uint8_t minDutyCh2;

// Sensor readings and outputs
extern float ambTempC, ambHum, pressureHpa, dewPointC;
extern float ringTempC, ch2TempC;
extern uint8_t dutyCh1, dutyCh2;
extern bool manualCh1, manualCh2; // true = manual mode (pot controls duty)
extern bool sensorOk;
