# Dew Heater — Celestron ring (Arduino Nano v3)

Two-channel heater controller, each channel regulated by its own PID:

- **CH1 — Celestron dew ring**: the ring's built-in 10k NTC temperature sensor
  (on A0) is the process variable; setpoint is `dewPoint + DEW_MARGIN_C`, where
  the dew point (Magnus formula) comes from the BME280's ambient temp/humidity.
- **CH2 — second heater channel**: 10k NTC thermistor on A1, held at
  `dewPoint + DEW_MARGIN_C` (same setpoint as CH1).

**Fail-safe**: if the BME280 is not detected, both heaters stay off and the
OLED shows an error.

A 128x64 I2C OLED shows ambient temperature, humidity, pressure, dew point, and
both channel temperatures with their duty cycles.

## Files

- `DewHeater.ino` — entry point: shared state, setup/loop, control law
- `config.h` — pins, I2C addresses, thermistor constants, PID defaults, timing
- `state.h` — shared runtime variables (extern declarations)
- `pid.h` — PID controller (header-only, anti-windup)
- `sensors.h/.cpp` — BME280 + thermistor acquisition, dew-point calculation
- `display.h/.cpp` — 128x64 OLED rendering (U8g2, SH1106/SSD1306 compatible)
- `serial_cmd.h/.cpp` — serial command interface (help/status/get/set/save/load)
- `settings.h/.cpp` — EEPROM persistence of runtime parameters
- `README.md` — this file

## Required libraries (Arduino IDE -> Library Manager)

- U8g2 (drives both SH1106 and SSD1306 128x64 panels)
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
| A0 | Ring thermistor divider: 10k pull-up to 5V, ring's NTC from A0 to GND |
| A1 | CH2 thermistor divider: 10k pull-up to 5V, NTC from A1 to GND |
| A2 | CH1 manual-mode potentiometer (wiper), ends to 5V/GND |
| A3 | CH2 manual-mode potentiometer (wiper), ends to 5V/GND |
| D2 | CH1 mode switch to GND (open = auto, closed = manual) |
| D3 | CH2 mode switch to GND (open = auto, closed = manual) |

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

## Serial interface (115200 baud)

Open the Serial Monitor / Plotter and type `help`. At startup the firmware
prints the BME280 detection result, the pin map and all current parameters.

| Command | Effect |
|---------|--------|
| `help` | list commands |
| `status` | ambient T/RH/P/DP, both channel temps and duties |
| `get` | dump all tunable parameters |
| `set margin <C>` | dew margin above dew point (setpoint offset for both channels) |
| `set ch1pid <kp> <ki> <kd>` | CH1 PID gains (integral reset) |
| `set ch2pid <kp> <ki> <kd>` | CH2 PID gains (integral reset) |
| `set ch1min <0-255>` / `set ch2min <0-255>` | minimum duty per channel |
| `save` | persist current parameters to EEPROM |
| `load` | reload parameters from EEPROM |
| `defaults` | restore `config.h` defaults (not saved until `save`) |

Parameters are persisted in EEPROM (address 0, magic byte `0xD2` guards
against stale/garbage data); saved settings are loaded automatically at boot.

## Control logic

- Each channel has its own PID (`PID` struct in `dew_heater.ino`) with
  conditional integration as anti-windup, output clamped to `[0, 255]`.
- **Auto mode** (mode switch open): setpoint `dewPoint + DEW_MARGIN_C` for both
  channels.
- **Manual mode** (mode switch closed to GND): the channel's potentiometer
  (A2/A3) sets duty directly, 0–255; the PID is reset while in manual so it
  doesn't wind up.
- Fail-safe unchanged: no BME280 -> both heaters off in either mode.
- OLED/serial show each channel's mode (`A`/`M` / `auto`/`MANUAL`).
- A per-channel `MIN_DUTY_*` is applied whenever the PID output is non-zero.
- PID runs at `SENSOR_INTERVAL_MS` (2 s); `PID_DT_S` is derived from it.
- Tune `CH1_K*`, `CH2_K*`, `MIN_DUTY_*`, `DEW_MARGIN_C` in `config.h` — the
  shipped values are conservative starting points; verify on the bench before a
  night out.
