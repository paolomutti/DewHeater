#pragma once

// ---- Pins (Arduino Nano v3) ----
static const uint8_t PIN_HEATER_PWM = 9;   // D9, PWM-capable -> 400W trigger module signal input
// I2C bus on Nano: SDA = A4, SCL = A5 (shared by OLED and BMP280)

// ---- I2C addresses ----
static const uint8_t OLED_ADDRESS   = 0x3C; // 7/8" 128x64 SSD1306 module
static const uint8_t BMP280_ADDRESS = 0x76; // SDO -> GND; use 0x77 if SDO -> VCC

// ---- Control tuning ----
static const float   DEW_MARGIN_C     = 2.0f;  // heat while T < dewpoint + margin
static const float   KP_PER_DEGREE    = 40.0f; // duty points per degree of error
static const uint8_t MIN_DUTY         = 60;    // minimum duty once heating is active
static const uint8_t PWM_MAX          = 255;

// ---- Timing ----
static const unsigned long SENSOR_INTERVAL_MS  = 2000;
static const unsigned long DISPLAY_INTERVAL_MS = 1000;
