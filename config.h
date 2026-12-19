#pragma once

#include <Arduino.h>

// ---- Pins (Arduino Nano v3) ----
static const uint8_t PIN_HEATER_CH1 = 9;  // D9 PWM  -> Celestron dew ring trigger
static const uint8_t PIN_HEATER_CH2 = 10; // D10 PWM -> second heater channel trigger
static const uint8_t PIN_THERM_CH1   = A0; // 10k NTC built into the Celestron ring
static const uint8_t PIN_THERM_CH2   = A1; // 10k NTC on the second heater channel
static const uint8_t PIN_MODE_CH1    = 2;  // D2, INPUT_PULLUP: LOW (switch to GND) = manual
static const uint8_t PIN_MODE_CH2    = 3;  // D3, same
static const uint8_t PIN_POT_CH1     = A2; // manual duty for CH1 (0-1023 -> 0-255)
static const uint8_t PIN_POT_CH2     = A3; // manual duty for CH2
// I2C bus on Nano: SDA = A4, SCL = A5 (shared by OLED and BME280)

// ---- I2C addresses ----
static const uint8_t OLED_ADDRESS   = 0x3C; // 128x64 SSD1306 module
static const uint8_t BME280_I2C_ADDR = 0x76; // SDO -> GND; use 0x77 if SDO -> VCC

// ---- Channel 1 PID: ring temp held at dewPoint + DEW_MARGIN_C ----
static const float   DEW_MARGIN_C = 2.0f;
static const float   CH1_KP = 40.0f;  // duty per degree of error
static const float   CH1_KI = 5.0f;   // duty per degree-second (integral)
static const float   CH1_KD = 10.0f;  // duty per degree/second (derivative)
static const uint8_t MIN_DUTY_CH1 = 60; // minimum duty once heating

// ---- Channel 2 PID: thermistor held at dewPoint + DEW_MARGIN_C (same as CH1) ----
static const float   CH2_KP = 20.0f;
static const float   CH2_KI = 3.0f;
static const float   CH2_KD = 5.0f;
static const uint8_t MIN_DUTY_CH2 = 40;

static const uint8_t PWM_MAX = 255;

// ---- Thermistors: 10k NTC ----
// Divider per channel: 10k pull-up to 5V on the analog pin, thermistor to GND.
static const float THERM_R25    = 10000.0f; // resistance at 25C
static const float THERM_BETA   = 3950.0f;  // beta constant (check datasheet)
static const float THERM_PULLUP = 10000.0f; // pull-up resistor
static const float T25_K        = 298.15f;  // 25C in Kelvin

// ---- Timing ----
static const unsigned long SENSOR_INTERVAL_MS  = 2000; // PID update period
static const unsigned long DISPLAY_INTERVAL_MS = 1000;
static const float         PID_DT_S            = SENSOR_INTERVAL_MS / 1000.0f;
