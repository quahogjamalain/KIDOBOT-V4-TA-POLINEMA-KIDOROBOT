#include <Arduino.h>

// ==========================================
// KONFIGURASI PIN ESP32 (Sesuaikan jika perlu)
// ==========================================
constexpr uint8_t PIN_TM_CLK = 17; // Hubungkan ke CLK (Pin 8 TM1640)
constexpr uint8_t PIN_TM_DIN = 18; // Hubungkan ke DIN (Pin 7 TM1640)

// ==========================================
// KONSTANTA PROTOKOL & PERINTAH TM1640
// ==========================================
namespace TM1640Cmd {
  constexpr uint8_t DATA_AUTO_INC  = 0x40; // Mode auto-increment address
  constexpr uint8_t DATA_FIXED_ADR = 0x44; // Mode fixed address
  constexpr uint8_t ADDR_START     = 0xC0; // Alamat awal GRID_1 (0xC0 - 0xCF)
  constexpr uint8_t DISP_OFF       = 0x80; // Display OFF
  constexpr uint8_t DISP_ON_BASE   = 0x88; // Display ON + brightness (0-7)
}

// ==========================================
// PEMETAAN BIT BERDASARKAN SKEMATIK
// ==========================================
// SEG_1 -> Bit 0 (Merah)
// SEG_2 -> Bit 1 (Hijau)
// SEG_3 -> Bit 2 (Biru)
// SEG_4 -> Bit 3 (Kuning)
enum class RgbColor : uint8_t {
  OFF     = 0b000,
  RED     = 0b001, // SEG_1
  GREEN   = 0b010, // SEG_2
  YELLOW  = 0b011, // SEG_1 + SEG_2
  BLUE    = 0b100, // SEG_3
  MAGENTA = 0b101, // SEG_1 + SEG_3
  CYAN    = 0b110, // SEG_2 + SEG_3
  WHITE   = 0b111  // SEG_1 + SEG_2 + SEG_3
};

class LedMatrixDriver {
private:
  uint8_t _clkPin;
  uint8_t _dinPin;
  uint8_t _gridBuffer[16]; // Buffer untuk GRID_1 (index 0) s/d GRID_16 (index 15)
  uint8_t _brightness;
  bool _displayOn;

  // Delay mikrodetik kecil agar sinyal stabil di ESP32 yang clock-nya cepat (240 MHz)
  inline void tickDelay() {
    delayMicroseconds(2);
  }

  void startSignal() {
    digitalWrite(_clkPin, HIGH);
    digitalWrite(_dinPin, HIGH);
    tickDelay();
    digitalWrite(_dinPin, LOW);
    tickDelay();
    digitalWrite(_clkPin, LOW);
    tickDelay();
  }

  void stopSignal() {
    digitalWrite(_clkPin, LOW);
    digitalWrite(_dinPin, LOW);
    tickDelay();
    digitalWrite(_clkPin, HIGH);
    tickDelay();
    digitalWrite(_dinPin, HIGH);
    tickDelay();
  }

  void writeByte(uint8_t data) {
    // TM1640 membaca data LSB-first saat CLK transisi LOW -> HIGH
    for (uint8_t i = 0; i < 8; i++) {
      digitalWrite(_clkPin, LOW);
      tickDelay();
      digitalWrite(_dinPin, (data & 0x01) ? HIGH : LOW);
      tickDelay();
      digitalWrite(_clkPin, HIGH);
      tickDelay();
      data >>= 1;
    }
  }

  void sendCommand(uint8_t cmd) {
    startSignal();
    writeByte(cmd);
    stopSignal();
  }

public:
  LedMatrixDriver(uint8_t clkPin, uint8_t dinPin)
    : _clkPin(clkPin), _dinPin(dinPin), _brightness(7), _displayOn(true) {
    memset(_gridBuffer, 0, sizeof(_gridBuffer));
  }

  void begin() {
    pinMode(_clkPin, OUTPUT);
    pinMode(_dinPin, OUTPUT);
    digitalWrite(_clkPin, HIGH);
    digitalWrite(_dinPin, HIGH);
    clear();
    update();
  }

  // Mengatur kecerahan (0 = paling redup, 7 = paling terang)
  void setBrightness(uint8_t level, bool on = true) {
    _brightness = (level > 7) ? 7 : level;
    _displayOn = on;
    uint8_t cmd = _displayOn ? (TM1640Cmd::DISP_ON_BASE | _brightness) : TM1640Cmd::DISP_OFF;
    sendCommand(cmd);
  }

  // Mengatur warna LED RGB pada indeks 0..7 (GRID_1..GRID_8)
  // Tanpa mengubah status LED Kuning di grid tersebut
  void setRgb(uint8_t index, RgbColor color) {
    if (index >= 8) return;
    _gridBuffer[index] = (_gridBuffer[index] & 0xF8) | (static_cast<uint8_t>(color) & 0x07);
  }

  // Mengatur LED Kuning (D9..D16) pada indeks 0..7 (GRID_1..GRID_8)
  // Tanpa mengubah warna LED RGB di grid tersebut
  void setYellow(uint8_t index, bool state) {
    if (index >= 8) return;
    if (state) {
      _gridBuffer[index] |= (1 << 3);  // Set bit 3 (SEG_4)
    } else {
      _gridBuffer[index] &= ~(1 << 3); // Clear bit 3 (SEG_4)
    }
  }

  // Mematikan semua LED di buffer
  void clear() {
    memset(_gridBuffer, 0, sizeof(_gridBuffer));
  }

  // Mengirim isi buffer ke IC TM1640
  void update() {
    // 1. Set mode auto-increment address
    sendCommand(TM1640Cmd::DATA_AUTO_INC);

    // 2. Kirim alamat awal (0xC0) diikuti 16 byte data GRID_1..GRID_16
    startSignal();
    writeByte(TM1640Cmd::ADDR_START);
    for (uint8_t i = 0; i < 16; i++) {
      writeByte(_gridBuffer[i]);
    }
    stopSignal();

    // 3. Pastikan display ON dengan level brightness aktif
    setBrightness(_brightness, _displayOn);
  }
};

// Inisialisasi objek driver
LedMatrixDriver ledDriver(PIN_TM_CLK, PIN_TM_DIN);

void setup() {
  Serial.begin(115200);
  ledDriver.begin();
  ledDriver.setBrightness(5); // Kecerahan level 5 (dari 0-7)
  Serial.println("TM1640 LED Driver Siap!");
}

void loop() {
  // ==========================================
  // CONTOH 1: Animasi Running RGB & Yellow
  // ==========================================
  const RgbColor palette[] = {
    RgbColor::RED, RgbColor::GREEN, RgbColor::BLUE,
    RgbColor::YELLOW, RgbColor::CYAN, RgbColor::MAGENTA, RgbColor::WHITE
  };

  for (uint8_t c = 0; c < 7; c++) {
    for (uint8_t i = 0; i < 8; i++) {
      ledDriver.clear();
      ledDriver.setRgb(i, palette[c]);     // Nyalakan 1 LED RGB (D17..D24)
      ledDriver.setYellow(7 - i, true);    // Nyalakan 1 LED Kuning arah berlawanan (D16..D9)
      ledDriver.update();
      delay(120);
    }
  }

  // ==========================================
  // CONTOH 2: Tes Semua Nyala & Dimming
  // ==========================================
  for (uint8_t i = 0; i < 8; i++) {
    ledDriver.setRgb(i, RgbColor::WHITE);
    ledDriver.setYellow(i, true);
  }
  ledDriver.update();

  // Efek bernapas (naik-turun brightness hardware TM1640)
  for (int b = 0; b <= 7; b++) {
    ledDriver.setBrightness(b);
    delay(80);
  }
  for (int b = 7; b >= 0; b--) {
    ledDriver.setBrightness(b);
    delay(80);
  }
  ledDriver.setBrightness(5);
}