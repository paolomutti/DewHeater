# Dew Heater — Celestron ring (Arduino Nano v3)

Automatic dew heater controller: reads temperature/humidity/pressure from a
BMP280, computes the dew point, and drives a 400W PWM trigger module that
switches the heater ring. Status shown on a 128x64 I2C OLED.

## Files

- `dew_heater.ino` — main sketch (setup/loop, dew point, control, display)
- `config.h` — pins, I2C addresses, control tuning
- `README.md` — this file

## Required libraries (Arduino IDE -> Library Manager)

- Adafruit SSD1306
- Adafruit GFX Library
- Adafruit BMP280 Library

## Wiring

| Nano v3 | Connects to |
|---------|-------------|
| A4 (SDA) | OLED SDA + BMP280 SDA |
| A5 (SCL) | OLED SCL + BMP280 SCL |
| 5V | OLED VCC, BMP280 VIN, trigger module VCC (verify module accepts 5V logic) |
| GND | OLED GND, BMP280 GND, trigger GND — common ground with the 12V supply |
| D9 (PWM) | 400W trigger module signal input |

The heater ring itself is powered from an external 12V supply through the
trigger module's load terminals — never from the Nano's 5V pin. Add a fuse on
the 12V line. Keep the ring's power ground tied to Nano GND.

BMP280 address: 0x76 with SDO -> GND (default in `config.h`), 0x77 with SDO -> VCC.

## Control logic

Dew point via Magnus formula. Duty is proportional to
`(dewPoint + DEW_MARGIN_C) - temperature`, clamped to `[MIN_DUTY, 255]`,
and 0 when the air is safely above the dew point.
