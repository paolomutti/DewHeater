#include "settings.h"
#include <EEPROM.h>
#include "config.h"
#include "state.h"

static const uint8_t EEPROM_MAGIC = 0xD1; // bump when the layout changes
static const int     EEPROM_ADDR  = 0;

struct Settings {
  uint8_t magic;
  float dewMarginC;
  float ch2SetpointC;
  float ch1Kp, ch1Ki, ch1Kd;
  float ch2Kp, ch2Ki, ch2Kd;
  uint8_t minDutyCh1;
  uint8_t minDutyCh2;
};

static void applySettings(const Settings &s) {
  dewMarginC   = s.dewMarginC;
  ch2SetpointC = s.ch2SetpointC;
  minDutyCh1   = s.minDutyCh1;
  minDutyCh2   = s.minDutyCh2;
  pidCh1.kp = s.ch1Kp; pidCh1.ki = s.ch1Ki; pidCh1.kd = s.ch1Kd;
  pidCh2.kp = s.ch2Kp; pidCh2.ki = s.ch2Ki; pidCh2.kd = s.ch2Kd;
}

bool loadSettings() {
  Settings s;
  EEPROM.get(EEPROM_ADDR, s);
  if (s.magic != EEPROM_MAGIC) return false;
  applySettings(s);
  return true;
}

void saveSettings() {
  Settings s;
  s.magic = EEPROM_MAGIC;
  s.dewMarginC   = dewMarginC;
  s.ch2SetpointC = ch2SetpointC;
  s.ch1Kp = pidCh1.kp; s.ch1Ki = pidCh1.ki; s.ch1Kd = pidCh1.kd;
  s.ch2Kp = pidCh2.kp; s.ch2Ki = pidCh2.ki; s.ch2Kd = pidCh2.kd;
  s.minDutyCh1   = minDutyCh1;
  s.minDutyCh2   = minDutyCh2;
  EEPROM.put(EEPROM_ADDR, s);
}

void loadDefaults() {
  dewMarginC   = DEW_MARGIN_C;
  ch2SetpointC = CH2_SETPOINT_C;
  minDutyCh1   = MIN_DUTY_CH1;
  minDutyCh2   = MIN_DUTY_CH2;
  pidCh1.kp = CH1_KP; pidCh1.ki = CH1_KI; pidCh1.kd = CH1_KD;
  pidCh2.kp = CH2_KP; pidCh2.ki = CH2_KI; pidCh2.kd = CH2_KD;
  pidCh1.reset();
  pidCh2.reset();
}
