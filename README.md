# Dew Heater — Celestron ring (Arduino Nano v3)

Two-channel heater controller:

- **CH1 — Celestron dew ring**: the ring's built-in 10k NTC temperature sensor
  (on A1) is the feedback; the BME280 supplies ambient humidity/temperature to
  compute the dew point (Magnus formula), and CH1 PWM is regulated to keep the
  ring at `dewPoint + DEW_MARGIN_C`.
- **CH2 — second heater channel**: a 10k NTC thermistor on A0 holds the channel
  at `CH2_SETPOINT_C`.

A 128x64 I2C OLED shows ambient temperature, humidity, pressure, dew point, and
both channel temperatures with their duty cycles.

## Files

- `dew_heater.ino` — main sketch (setup/loop, dew point, control, display)
- `config.h` — pins, I2C addresses, thermistor constants, control tuning
- `README.md` — this file

## Required libraries (Arduino IDE -> Library Manager)

- Adafruit SSD1306
- Adafruit GFX Library
- Adafruit BME280 Library

## Wiring

| Nano v3 | Connects to |
|---------|-------------|
| A4 (SDA) | OLED SDA + BME280 SDA |
| A5 (SCL) | OLED SCL + BME280 SCL |
| 5V | OLED VCC, BME280 VIN, trigger modules VCC (verify 5V logic), thermistor pull-ups |
| GND | OLED GND, BME280 GND, both triggers GND, thermistors — common ground with the 12V supply |
| D9 (PWM) | CH1 trigger signal input (Celestron ring) |
| D10 (PWM) | CH2 trigger signal input |
| A1 | Ring thermistor divider: 10k pull-up to 5V, ring's NTC from A1 to GND |
| A0 | CH2 thermistor divider: 10k pull-up to 5V, NTC from A0 to GND |

Each heater is powered from an external 12V supply through its trigger
module's load terminals — never from the Nano's 5V pin. Fuse the 12V line and
tie its ground to Nano GND.

BME280 address: 0x76 with SDO -> GND (default in `config.h`), 0x77 with SDO -> VCC.

## Display layout

```
Amb 21.3C RH 45%
1013hPa DP 10.2C
CH1ring 12.5C 120
CH2thrm 25.0C  80
```

CH1 shows the ring's own sensor temperature; CH2 shows its thermistor temperature.

## Control logic

- CH1: duty proportional to `(dewPoint + DEW_MARGIN_C) - ringTemp`, clamped to
  `[MIN_DUTY_CH1, 255]`; zero when the ring is at/above target. If the BME280
  is missing there is no dew point, so CH1 stays off (fail-safe).
- CH2: duty proportional to `CH2_SETPOINT_C - ch2Temp`, clamped to
  `[MIN_DUTY_CH2, 255]`; zero when at/above setpoint. Works without the BME280.
- Tune `DEW_MARGIN_C`, `KP_*`, `MIN_DUTY_*` and `CH2_SETPOINT_C` in `config.h`.
