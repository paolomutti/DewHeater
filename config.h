#pragma once

// ---- Pins (Arduino Nano v3) ----
static const uint8_t PIN_HEATER_CH1 = 9;  // D9 PWM  -> Celestron dew ring trigger
static const uint8_t PIN_HEATER_CH2 = 10; // D10 PWM -> second heater channel trigger
static const uint8_t PIN_THERM_CH1   = A1; // 10k NTC built into the Celestron ring
static const uint8_t PIN_THERM_CH2   = A0; // 10k NTC on the second heater channel
// I2C bus on Nano: SDA = A4, SCL = A5 (shared by OLED and BME280)

// ---- I2C addresses ----
static const uint8_t OLED_ADDRESS   = 0x3C; // 128x64 SSD1306 module
static const uint8_t BME280_ADDRESS = 0x76; // SDO -> GND; use 0x77 if SDO -> VCC

// ---- Channel 1: Celestron ring, dew-point control on the ring's own sensor ----
static const float   DEW_MARGIN_C  = 2.0f;  // heat while ringT < dewpoint + margin
static const float   KP_CH1        = 40.0f; // duty points per degree of error
static const uint8_t MIN_DUTY_CH1  = 60;   // minimum duty once heating

// ---- Channel 2: thermistor-feedback setpoint control ----
static const float   CH2_SETPOINT_C = 30.0f; // hold thermistor at this temperature
static const float   KP_CH2         = 20.0f;
static const uint8_t MIN_DUTY_CH2   = 40;

static const uint8_t PWM_MAX = 255;

// ---- Thermistors: 10k NTC ----
// Divider per channel: 10k pull-up to 5V on the analog pin, thermistor to GND.
static const float THERM_R25    = 10000.0f; // resistance at 25C
static const float THERM_BETA   = 3950.0f;  // beta constant (check datasheet)
static const float THERM_PULLUP = 10000.0f; // pull-up resistor
static const float T25_K        = 298.15f;  // 25C in Kelvin

// ---- Timing ----
static const unsigned long SENSOR_INTERVAL_MS  = 2000;
static const unsigned long DISPLAY_INTERVAL_MS = 1000;
