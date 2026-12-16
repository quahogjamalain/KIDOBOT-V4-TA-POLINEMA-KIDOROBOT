#include <Arduino.h>
#include <Wire.h>

constexpr uint8_t pcf_addr = 0x20; // Pastikan sesuai tipe IC (0x20-0x27 untuk PCF8574/T, 0x38-0x3F untuk PCF8574AT)
constexpr uint32_t POLL_INTERVAL_MS = 20; // Interval sampling tiap 20 ms

uint8_t lastPortState = 0xFF;
uint32_t lastPollTime = 0;

void write_pcf(uint8_t data) {
  Wire.beginTransmission(pcf_addr);
  Wire.write(data); // Diperbaiki dari Wire.beginTransmission(data)
  Wire.endTransmission();
}

uint8_t readPCF() {
  Wire.requestFrom(pcf_addr, static_cast<uint8_t>(1));
  if (Wire.available()) {
    return Wire.read();
  }
  return lastPortState; // Pertahankan state terakhir jika gagal baca
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(100000); // Maksimal 100 kHz sesuai spesifikasi PCF8574

  // Set semua pin P0-P7 ke HIGH (weak pull-up aktif untuk input aktif LOW)
  write_pcf(0xFF);
  lastPortState = readPCF();
}

void loop() {
  uint32_t now = millis();
  if (now - lastPollTime >= POLL_INTERVAL_MS) {
    lastPollTime = now;

    uint8_t portState = readPCF();

    // Deteksi perubahan status byte dibanding pembacaan sebelumnya
    if (portState != lastPortState) {
      for (uint8_t pin = 0; pin < 8; pin++) {
        bool wasPressed = !(lastPortState & (1 << pin));
        bool isPressed  = !(portState & (1 << pin));

        // Tombol baru ditekan (transisi HIGH -> LOW pada pin)
        if (!wasPressed && isPressed) {
          Serial.printf("Tombol P%d ditekan! (Byte: 0x%02X)\n", pin, portState);
        }
        // Tombol baru dilepas (transisi LOW -> HIGH pada pin)
        else if (wasPressed && !isPressed) {
          Serial.printf("Tombol P%d dilepas! (Byte: 0x%02X)\n", pin, portState);
        }
      }
      lastPortState = portState;
    }
  }
}