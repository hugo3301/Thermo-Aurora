#include <Arduino.h>
#include <OneWire.h>

OneWire bus(3);

void setup() {
  Serial.begin(9600);
}

void loop() {
  const unsigned long start = millis();
  byte data[9];
  Serial.print(F("T1,DS18B20,"));
  if (!bus.reset()) {
    Serial.println(F(",NO_SENSOR"));
  } else {
    bus.skip(); // Exactly one externally powered sensor on D3.
    bus.write(0x44);
    delay(760);
    if (!bus.read_bit() || !bus.reset()) {
      Serial.println(F(",TIMEOUT"));
    } else {
      bus.skip();
      bus.write(0xBE);
      bus.read_bytes(data, sizeof data);
      int16_t raw = int16_t(uint16_t(data[1]) << 8 | data[0]);
      if (OneWire::crc8(data, 8) != data[8] || data[4] == 0) {
        Serial.println(F(",BAD_DATA"));
      } else if (raw < -55 * 16 || raw > 125 * 16) {
        Serial.println(F(",RANGE"));
      } else {
        Serial.print(raw / 16.0, 2);
        Serial.println(F(",OK"));
      }
    }
  }
  while (millis() - start < 1000) delay(1);
}
