// Standalone I2C scanner. Upload, open Serial Monitor at 115200 baud,
// read the addresses. Then upload the main DewHeater sketch again.
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  while (!Serial) { } // wait for monitor (native USB boards)
  Wire.begin();
  Serial.println(F("I2C scan start (SDA=A4, SCL=A5)"));
}

void loop() {
  byte err, addr;
  int found = 0;
  for (addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    err = Wire.endTransmission();
    if (err == 0) {
      Serial.print(F("device at 0x"));
      if (addr < 16) Serial.print('0');
      Serial.println(addr, HEX);
      found++;
    }
  }
  Serial.print(found);
  Serial.println(F(" device(s) found"));
  delay(3000);
}
