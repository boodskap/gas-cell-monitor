// The ADS1115 converter and the cartridge's 24LC02 memory on one pair of wires. The radio uses the
// XIAO's usual I2C pins, so this speaks I2C on two others, slowly and in plain code. Each wire needs a
// resistor of 10 kOhm to 3V3, which most bought converter boards already have.
#pragma once
#include <Arduino.h>

class TwoWire2 {
 public:
  TwoWire2(uint8_t clock, uint8_t data) : clock_(clock), data_(data) {}

  void begin() {
    release(data_);
    release(clock_);
    // If a restart cut off an answer, a chip still holds the data wire. Nine clocks free it.
    for (int i = 0; i < 9; i++) readBit();
    stop();
  }

  // Sends bytes to a chip. Returns whether it took them all.
  bool send(uint8_t address, const uint8_t* bytes, uint8_t count) {
    start();
    bool taken = write(address << 1);
    for (uint8_t i = 0; taken && i < count; i++) taken = write(bytes[i]);
    stop();
    return taken;
  }
  // Reads bytes from the place `from` in a chip.
  bool fetch(uint8_t address, uint8_t from, uint8_t* bytes, uint8_t count) {
    if (!send(address, &from, 1)) return false;
    start();
    if (!write(address << 1 | 1)) return stop(), false;
    for (uint8_t i = 0; i < count; i++) bytes[i] = readByte(i + 1 < count);
    stop();
    return true;
  }

  // Holds the data wire at 0 V while the clock wire rests high. For the chips this is only a start
  // and, on letting go, a stop, with nothing between. The wire also shifts the cell a little, through
  // 10 MOhm, so this is the test pulse.
  void holdData() { low(data_); }
  void letGoData() { release(data_); }

 private:
  void low(uint8_t pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    delayMicroseconds(5);
  }
  void release(uint8_t pin) {
    pinMode(pin, INPUT);
    delayMicroseconds(5);
  }
  void start() {
    release(data_);
    release(clock_);
    low(data_);
    low(clock_);
  }
  void stop() {
    low(data_);
    release(clock_);
    release(data_);
  }
  bool readBit() {
    release(data_);
    release(clock_);
    const bool bit = digitalRead(data_) == HIGH;
    low(clock_);
    return bit;
  }
  void writeBit(bool bit) {
    if (bit) release(data_);
    else low(data_);
    release(clock_);
    low(clock_);
  }
  bool write(uint8_t byte) {
    for (int i = 7; i >= 0; i--) writeBit(byte >> i & 1);
    return !readBit();
  }
  uint8_t readByte(bool more) {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) byte = byte << 1 | readBit();
    writeBit(!more);
    return byte;
  }
  uint8_t clock_, data_;
};

// One reading takes up to 139 ms. ask() starts it and answer() fetches it two ticks later, so that the
// alarm's task never waits.
class Converter {
 public:
  enum Input : uint8_t { kCell = 0, kCounter = 6, kReference = 7 };  // A0 - A1, A2, A3
  // Full scale in mV by the chip's own number. 5 is the finest.
  static float fullScaleMv(uint8_t gain) { return gain == 1 ? 4096 : gain == 2 ? 2048 : gain == 3 ? 1024 : gain == 4 ? 512 : 256; }

  explicit Converter(TwoWire2& wire) : wire_(wire) {}

  bool ask(Input input, uint8_t gain) {
    gain_ = gain;
    asked_ = static_cast<uint16_t>(0x8000 | input << 12 | gain << 9 | 0x0103);  // one reading at 8 a second
    const uint8_t bytes[3] = {1, static_cast<uint8_t>(asked_ >> 8), static_cast<uint8_t>(asked_)};
    return wire_.send(kAddress, bytes, 3);
  }
  bool answer(float& mv, bool& atEnd) {
    uint8_t bytes[2];
    if (!wire_.fetch(kAddress, 1, bytes, 2)) return false;
    // The chip gives its orders back, with the first bit set once it is ready.
    if ((bytes[0] << 8 | bytes[1]) != asked_) return false;
    if (!wire_.fetch(kAddress, 0, bytes, 2)) return false;
    const int16_t counts = static_cast<int16_t>(bytes[0] << 8 | bytes[1]);
    atEnd = counts >= 32700 || counts <= -32700;
    mv = counts * fullScaleMv(gain_) / 32768;
    return true;
  }

 private:
  static constexpr uint8_t kAddress = 0x48;  // ADDR joined to GND
  TwoWire2& wire_;
  uint8_t gain_ = 5;
  uint16_t asked_ = 0;
};

// The 24LC02 in the cartridge. It writes at most 8 bytes at a time and then needs 5 ms.
class Memory {
 public:
  explicit Memory(TwoWire2& wire) : wire_(wire) {}
  bool present() { return wire_.send(kAddress, nullptr, 0); }
  bool read(uint8_t* bytes, uint8_t count) { return wire_.fetch(kAddress, 0, bytes, count); }
  bool write(const uint8_t* bytes, uint8_t count) {
    for (uint8_t at = 0; at < count; at += 8) {
      uint8_t page[9] = {at};
      const uint8_t size = count - at < 8 ? count - at : 8;
      memcpy(page + 1, bytes + at, size);
      if (!wire_.send(kAddress, page, size + 1)) return false;
      delay(10);
    }
    return true;
  }
 private:
  static constexpr uint8_t kAddress = 0x50;
  TwoWire2& wire_;
};
