#include <Arduino.h>
#include <OneWire.h>
#include <SoftwareSerial.h>

SoftwareSerial bluetooth(10, 11); // RX, TX through divider to HC-05 RXD

class SensorOutput : public Print {
public:
  size_t write(uint8_t value) override {
    Serial.write(value);
    return bluetooth.write(value);
  }
} output;

OneWire bus(3);

void setup() {
  Serial.begin(9600);
  bluetooth.begin(9600);
  bluetooth.stopListening(); // Transmit only, leave OneWire timing undisturbed.
}

void loop() {
  const unsigned long start = millis();
  byte data[9];
  output.print(F("T1,DS18B20,"));
  if (!bus.reset()) {
    output.println(F(",NO_SENSOR"));
  } else {
    bus.skip(); // Exactly one externally powered sensor on D3.
    bus.write(0x44);
    delay(760);
    if (!bus.read_bit() || !bus.reset()) {
      output.println(F(",TIMEOUT"));
    } else {
      bus.skip();
      bus.write(0xBE);
      bus.read_bytes(data, sizeof data);
      int16_t raw = int16_t(uint16_t(data[1]) << 8 | data[0]);
      if (OneWire::crc8(data, 8) != data[8] || data[4] == 0) {
        output.println(F(",BAD_DATA"));
      } else if (raw < -55 * 16 || raw > 125 * 16) {
        output.println(F(",RANGE"));
      } else {
        output.print(raw / 16.0, 2);
        output.println(F(",OK"));
      }
    }
  }
  while (millis() - start < 1000) delay(1);
}
