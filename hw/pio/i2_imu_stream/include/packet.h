// packet.h - one fixed-size binary packet, sent once per control step.
// Same file in the IMU project and the motor firmware.
#pragma once
#include <stdint.h>
#include <stddef.h>

constexpr uint8_t kSync0 = 0xAA;  // never appears in ASCII text,
constexpr uint8_t kSync1 = 0x55;  // so text replies can't fake a start

constexpr uint8_t kTypeImu = 1;
constexpr uint8_t kTypeMotor = 2;

struct __attribute__((packed)) Packet {
  uint8_t sync0;     // kSync0
  uint8_t sync1;     // kSync1
  uint8_t type;      // kTypeImu or kTypeMotor
  uint16_t seq;      // +1 every packet; a jump on the Mac = lost packets
  uint32_t t_us;     // micros() at the start of the step
  int16_t data[8];   // meaning depends on type
  uint16_t crc;      // CRC-16/CCITT-FALSE over type .. data
};
// 2 + 1 + 2 + 4 + 16 + 2 = 27 bytes. If this fails, the Python side breaks.
static_assert(sizeof(Packet) == 27, "Packet must be 27 bytes");

// CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF, no reflection, no final XOR.
// Check value: the 9 bytes "123456789" give 0x29B1.
inline uint16_t crc16(const uint8_t* data, size_t n) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < n; ++i) {
    crc ^= static_cast<uint16_t>(data[i]) << 8;
    for (uint8_t bit = 0; bit < 8; ++bit) {
      if (crc & 0x8000) {
        crc = static_cast<uint16_t>((crc << 1) ^ 0x1021);
      } else {
        crc = static_cast<uint16_t>(crc << 1);
      }
    }
  }
  return crc;
}

// Fill sync, seq and crc, leaving type, t_us and data as the caller set them.
inline void finishPacket(Packet& p, uint16_t seq) {
  p.sync0 = kSync0;
  p.sync1 = kSync1;
  p.seq = seq;
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&p);
  // CRC covers everything after the two sync bytes and before the crc field.
  p.crc = crc16(bytes + 2, sizeof(Packet) - 4);
}