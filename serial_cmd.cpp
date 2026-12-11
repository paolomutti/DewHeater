#include "serial_cmd.h"
#include <Arduino.h>
#include "config.h"
#include "state.h"
#include "settings.h"

static const unsigned long SERIAL_BAUD = 115200;
static const size_t CMD_BUF_LEN = 64;
static char cmdBuf[CMD_BUF_LEN];
static size_t cmdLen = 0;

void serialInit() {
  Serial.begin(SERIAL_BAUD);
}

void printParams() {
  Serial.println(F("--- parameters ---"));
  Serial.print(F("margin_dew   C : ")); Serial.println(dewMarginC, 2);
  Serial.print(F("setpoint_ch2 C : ")); Serial.println(ch2SetpointC, 2);
  Serial.print(F("pid_ch1 kp ki kd : ")); Serial.print(pidCh1.kp); Serial.print(' ');
  Serial.print(pidCh1.ki); Serial.print(' '); Serial.println(pidCh1.kd);
  Serial.print(F("pid_ch2 kp ki kd : ")); Serial.print(pidCh2.kp); Serial.print(' ');
  Serial.print(pidCh2.ki); Serial.print(' '); Serial.println(pidCh2.kd);
  Serial.print(F("min_duty_ch1   : ")); Serial.println(minDutyCh1);
  Serial.print(F("min_duty_ch2   : ")); Serial.println(minDutyCh2);
}

static void printStatus() {
  Serial.println(F("--- status ---"));
  if (!sensorOk) {
    Serial.println(F("BME280: NOT FOUND (heaters OFF)"));
  } else {
    Serial.print(F("amb C / RH% / hPa / DP C : "));
    Serial.print(ambTempC, 1); Serial.print(F(" / "));
    Serial.print(ambHum, 1); Serial.print(F(" / "));
    Serial.print(pressureHpa, 0); Serial.print(F(" / "));
    Serial.println(dewPointC, 1);
  }
  Serial.print(F("CH1 ring C / duty : ")); Serial.print(ringTempC, 1);
  Serial.print(F(" / ")); Serial.println(dutyCh1);
  Serial.print(F("CH2 thrm C / duty : ")); Serial.print(ch2TempC, 1);
  Serial.print(F(" / ")); Serial.println(dutyCh2);
}

static void printHelp() {
  Serial.println(F("--- commands ---"));
  Serial.println(F("help                 this list"));
  Serial.println(F("status               sensor readings + duties"));
  Serial.println(F("get                  current parameters"));
  Serial.println(F("set margin <C>       dew margin above dew point (CH1)"));
  Serial.println(F("set setpoint <C>     CH2 temperature setpoint"));
  Serial.println(F("set ch1pid <kp> <ki> <kd>"));
  Serial.println(F("set ch2pid <kp> <ki> <kd>"));
  Serial.println(F("set ch1min <0-255>   CH1 minimum duty"));
  Serial.println(F("set ch2min <0-255>   CH2 minimum duty"));
  Serial.println(F("save                 persist parameters to EEPROM"));
  Serial.println(F("load                 reload parameters from EEPROM"));
  Serial.println(F("defaults             restore config.h defaults (not saved)"));
}

static void handleSet(char *key) {
  if (!key) { Serial.println(F("usage: set <param> <value...>")); return; }
  char *a = strtok(NULL, " ");
  if (strcmp(key, "margin") == 0 && a) {
    dewMarginC = atof(a);
  } else if (strcmp(key, "setpoint") == 0 && a) {
    ch2SetpointC = atof(a);
  } else if (strcmp(key, "ch1pid") == 0 && a) {
    char *b = strtok(NULL, " ");
    char *c = strtok(NULL, " ");
    if (b && c) { pidCh1.kp = atof(a); pidCh1.ki = atof(b); pidCh1.kd = atof(c); pidCh1.reset(); }
  } else if (strcmp(key, "ch2pid") == 0 && a) {
    char *b = strtok(NULL, " ");
    char *c = strtok(NULL, " ");
    if (b && c) { pidCh2.kp = atof(a); pidCh2.ki = atof(b); pidCh2.kd = atof(c); pidCh2.reset(); }
  } else if (strcmp(key, "ch1min") == 0 && a) {
    minDutyCh1 = (uint8_t)constrain(atoi(a), 0, PWM_MAX);
  } else if (strcmp(key, "ch2min") == 0 && a) {
    minDutyCh2 = (uint8_t)constrain(atoi(a), 0, PWM_MAX);
  } else {
    Serial.println(F("unknown parameter, 'help' for list"));
    return;
  }
  Serial.print(key); Serial.println(F(" updated"));
}

static void processCommand(char *line) {
  char *cmd = strtok(line, " ");
  if (!cmd) return;
  if (strcmp(cmd, "help") == 0) printHelp();
  else if (strcmp(cmd, "status") == 0) printStatus();
  else if (strcmp(cmd, "get") == 0) printParams();
  else if (strcmp(cmd, "set") == 0) handleSet(strtok(NULL, " "));
  else if (strcmp(cmd, "save") == 0) { saveSettings(); Serial.println(F("settings saved to EEPROM")); }
  else if (strcmp(cmd, "load") == 0) {
    if (loadSettings()) { Serial.println(F("settings loaded from EEPROM")); printParams(); }
    else Serial.println(F("no valid settings in EEPROM"));
  }
  else if (strcmp(cmd, "defaults") == 0) { loadDefaults(); Serial.println(F("config.h defaults restored (use 'save' to persist)")); }
  else Serial.println(F("unknown command, 'help' for list"));
}

void handleSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      cmdBuf[cmdLen] = '\0';
      if (cmdLen > 0) processCommand(cmdBuf);
      cmdLen = 0;
    } else if (cmdLen < CMD_BUF_LEN - 1) {
      cmdBuf[cmdLen++] = c;
    }
  }
}
