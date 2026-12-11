#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>
#include "config.h"

Adafruit_SSD1306 display(128, 64, &Wire, -1);
Adafruit_BME280 bme;

// Simple PID with conditional integration (anti-windup).
struct PID {
  float kp, ki, kd;
  float integral = 0.0f;
  float prevError = 0.0f;
  bool hasPrev = false;

  PID(float p, float i, float d) : kp(p), ki(i), kd(d) {}

  void reset() {
    integral = 0.0f;
    hasPrev = false;
  }

  float update(float setpoint, float input, float dt) {
    float error = setpoint - input;
    float derivative = hasPrev ? (error - prevError) / dt : 0.0f;
    float output = kp * error + ki * integral + kd * derivative;
    // only integrate while the output is unsaturated
    if (output > 0.0f && output < (float)PWM_MAX) {
      integral += error * dt;
    }
    prevError = error;
    hasPrev = true;
    if (output < 0.0f) output = 0.0f;
    if (output > (float)PWM_MAX) output = PWM_MAX;
    return output;
  }
};

PID pidCh1(CH1_KP, CH1_KI, CH1_KD);
PID pidCh2(CH2_KP, CH2_KI, CH2_KD);

// Runtime-tunable parameters (defaults from config.h)
float dewMarginC = DEW_MARGIN_C;
float ch2SetpointC = CH2_SETPOINT_C;
uint8_t minDutyCh1 = MIN_DUTY_CH1;
uint8_t minDutyCh2 = MIN_DUTY_CH2;

float ambTempC = NAN, ambHum = NAN, pressureHpa = NAN, dewPointC = NAN;
float ringTempC = NAN, ch2TempC = NAN;
uint8_t dutyCh1 = 0, dutyCh2 = 0;
bool sensorOk = false;
unsigned long lastSensorMs = 0, lastDisplayMs = 0;

float computeDewPoint(float t, float rh) {
  // Magnus formula
  const float a = 17.62f, b = 243.12f;
  float alpha = log(rh / 100.0f) + (a * t) / (b + t);
  return (b * alpha) / (a - alpha);
}

float readThermistorC(uint8_t pin) {
  int raw = analogRead(pin);
  if (raw < 1) raw = 1;
  if (raw > 1022) raw = 1022;
  float r = THERM_PULLUP * (float)raw / (1023.0f - (float)raw);
  float tK = 1.0f / (1.0f / T25_K + log(r / THERM_R25) / THERM_BETA);
  return tK - 273.15f;
}

uint8_t applyMinDuty(float output, uint8_t minDuty) {
  if (output <= 0.0f) return 0;
  if (output < (float)minDuty) return minDuty;
  return (uint8_t)output;
}

// ---------- Serial ----------

static const unsigned long SERIAL_BAUD = 115200;
static const size_t CMD_BUF_LEN = 64;
char cmdBuf[CMD_BUF_LEN];
size_t cmdLen = 0;

void printParams() {
  Serial.println("--- parameters ---");
  Serial.print("margin_dew   C : "); Serial.println(dewMarginC, 2);
  Serial.print("setpoint_ch2 C : "); Serial.println(ch2SetpointC, 2);
  Serial.print("pid_ch1 kp ki kd : "); Serial.print(pidCh1.kp); Serial.print(' ');
  Serial.print(pidCh1.ki); Serial.print(' '); Serial.println(pidCh1.kd);
  Serial.print("pid_ch2 kp ki kd : "); Serial.print(pidCh2.kp); Serial.print(' ');
  Serial.print(pidCh2.ki); Serial.print(' '); Serial.println(pidCh2.kd);
  Serial.print("min_duty_ch1   : "); Serial.println(minDutyCh1);
  Serial.print("min_duty_ch2   : "); Serial.println(minDutyCh2);
}

void printStatus() {
  Serial.println("--- status ---");
  if (!sensorOk) {
    Serial.println("BME280: NOT FOUND (heaters OFF)");
  } else {
    Serial.print("amb C / RH% / hPa / DP C : ");
    Serial.print(ambTempC, 1); Serial.print(" / ");
    Serial.print(ambHum, 1); Serial.print(" / ");
    Serial.print(pressureHpa, 0); Serial.print(" / ");
    Serial.println(dewPointC, 1);
  }
  Serial.print("CH1 ring C / duty : "); Serial.print(ringTempC, 1);
  Serial.print(" / "); Serial.println(dutyCh1);
  Serial.print("CH2 thrm C / duty : "); Serial.print(ch2TempC, 1);
  Serial.print(" / "); Serial.println(dutyCh2);
}

void printHelp() {
  Serial.println("--- commands ---");
  Serial.println("help                 this list");
  Serial.println("status               sensor readings + duties");
  Serial.println("get                  current parameters");
  Serial.println("set margin <C>       dew margin above dew point (CH1)");
  Serial.println("set setpoint <C>     CH2 temperature setpoint");
  Serial.println("set ch1pid <kp> <ki> <kd>");
  Serial.println("set ch2pid <kp> <ki> <kd>");
  Serial.println("set ch1min <0-255>   CH1 minimum duty");
  Serial.println("set ch2min <0-255>   CH2 minimum duty");
}

void handleSet(char *key) {
  if (!key) { Serial.println("usage: set <param> <value...>"); return; }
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
    Serial.println("unknown parameter, 'help' for list");
    return;
  }
  Serial.print(key); Serial.println(" updated");
}

void processCommand(char *line) {
  char *cmd = strtok(line, " ");
  if (!cmd) return;
  if (strcmp(cmd, "help") == 0) printHelp();
  else if (strcmp(cmd, "status") == 0) printStatus();
  else if (strcmp(cmd, "get") == 0) printParams();
  else if (strcmp(cmd, "set") == 0) handleSet(strtok(NULL, " "));
  else Serial.println("unknown command, 'help' for list");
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

// ---------- Display ----------

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  char line[24];
  if (!sensorOk) {
    display.println("BME280 not found!");
    display.println("heaters OFF");
  } else {
    snprintf(line, sizeof(line), "Amb %4.1fC RH %3.0f%%", ambTempC, ambHum);
    display.println(line);
    snprintf(line, sizeof(line), "%4.0fhPa DP %4.1fC", pressureHpa, dewPointC);
    display.println(line);
  }
  snprintf(line, sizeof(line), "CH1ring %4.1fC %3d", ringTempC, dutyCh1);
  display.println(line);
  snprintf(line, sizeof(line), "CH2thrm %4.1fC %3d", ch2TempC, dutyCh2);
  display.println(line);
  display.display();
}

void setup() {
  pinMode(PIN_HEATER_CH1, OUTPUT);
  pinMode(PIN_HEATER_CH2, OUTPUT);
  analogWrite(PIN_HEATER_CH1, 0); // both heaters off at boot
  analogWrite(PIN_HEATER_CH2, 0);

  Serial.begin(SERIAL_BAUD);

  Wire.begin();
  Wire.setClock(400000);

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Dew Heater");
  display.println("booting...");
  display.display();

  sensorOk = bme.begin(BME280_ADDRESS);
  if (!sensorOk) sensorOk = bme.begin(0x77); // fallback alt address

  // Startup info over serial
  Serial.println("=== Dew Heater (Nano v3) ===");
  Serial.print("BME280 @0x"); Serial.print(BME280_ADDRESS, HEX);
  Serial.println(sensorOk ? " OK" : " NOT FOUND (heaters will stay OFF)");
  Serial.println("OLED 128x64 @0x3C, CH1 PWM=D9 ring-therm=A1, CH2 PWM=D10 therm=A0");
  Serial.println("Type 'help' for commands.");
  printParams();
}

void loop() {
  unsigned long now = millis();

  handleSerial();

  if (now - lastSensorMs >= SENSOR_INTERVAL_MS) {
    lastSensorMs = now;
    if (sensorOk) {
      ambTempC    = bme.readTemperature();
      ambHum      = bme.readHumidity();
      pressureHpa = bme.readPressure() / 100.0f;
      dewPointC   = computeDewPoint(ambTempC, ambHum);
      ringTempC   = readThermistorC(PIN_THERM_CH1);
      ch2TempC    = readThermistorC(PIN_THERM_CH2);
      // CH1: ring held at dew point + margin
      dutyCh1 = applyMinDuty(pidCh1.update(dewPointC + dewMarginC, ringTempC, PID_DT_S),
                             minDutyCh1);
      // CH2: held at its own setpoint
      dutyCh2 = applyMinDuty(pidCh2.update(ch2SetpointC, ch2TempC, PID_DT_S),
                             minDutyCh2);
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
