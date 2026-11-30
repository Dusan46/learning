// I2 - IMU at a fixed 100 Hz, streamed to the Mac as binary packets.
// The IMU part is the same register reads as Listing 1 (I1)
#include <Arduino.h>
#include <Wire.h>
#include <util/atomic.h>
#include "packet.h"

// ---------- 1. MPU-6500 registers (RM-MPU-6500A) ----------
namespace imu {
constexpr uint8_t kAddr = 0x68;            // 0x69 if AD0 pin is high
constexpr uint8_t kRegConfig = 0x1A;       // CONFIG: DLPF_CFG in bits [2:0]
constexpr uint8_t kRegGyroConfig = 0x1B;   // GYRO_CONFIG: FS_SEL in bits [4:3]
constexpr uint8_t kRegAccelConfig = 0x1C;  // ACCEL_CONFIG: ACCEL_FS_SEL in bits [4:3]
constexpr uint8_t kRegAccelConfig2 = 0x1D; // ACCEL_CONFIG2: A_DLPF_CFG in bits [2:0]
constexpr uint8_t kRegAccelXoutH = 0x3B;   // first of 14 data bytes
constexpr uint8_t kRegPwrMgmt1 = 0x6B;     // PWR_MGMT_1: SLEEP is bit 6
constexpr uint8_t kRegWhoAmI = 0x75;       // 0x70 on the MPU-6500 (0x68 on a 6050)
constexpr uint8_t kWhoAmIValue = 0x70;

bool writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(kAddr);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;  // 0 = success, see the Wire reference
}

// Write the register address, then read n bytes starting there.
// endTransmission(false) keeps the bus (a "repeated start").
bool readRegs(uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(kAddr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(kAddr, n) != n) {
    return false;
  }
  for (uint8_t i = 0; i < n; ++i) {
    buf[i] = Wire.read();
  }
  return true;
}

bool begin() {
  uint8_t id = 0;
  if (!readRegs(kRegWhoAmI, &id, 1) || id != kWhoAmIValue) {
    return false;
  }
  const bool ok = writeReg(kRegPwrMgmt1, 0x01)       // wake, PLL clock
                  && writeReg(kRegConfig, 0x03)       // gyro DLPF ~41 Hz
                  && writeReg(kRegAccelConfig2, 0x03)  // accel DLPF ~45 Hz
                  && writeReg(kRegGyroConfig, 1 << 3)  // +/-500 deg/s
                  && writeReg(kRegAccelConfig, 1 << 3);  // +/-4 g
  delay(100);  // let the gyro clock settle
  return ok;
}

// The data registers are big-endian: high byte first.
int16_t be16(const uint8_t* p) {
  return static_cast<int16_t>(static_cast<uint16_t>(p[0]) << 8 | p[1]);
}

struct Raw {
  int16_t ax, ay, az, temp, gx, gy, gz;
};

bool read(Raw& r) {
  uint8_t b[14];
  if (!readRegs(kRegAccelXoutH, b, 14)) {
    return false;
  }
  r.ax = be16(&b[0]);
  r.ay = be16(&b[2]);
  r.az = be16(&b[4]);
  r.temp = be16(&b[6]);
  r.gx = be16(&b[8]);
  r.gy = be16(&b[10]);
  r.gz = be16(&b[12]);
  return true;
}
}  // namespace imu

// ---------- 2. 100 Hz tick from Timer1 (C2 code) ----------
volatile uint8_t g_subTicks = 0;
volatile bool g_stepDue = false;
volatile bool g_inStep = false;     // true while controlStep() runs
volatile uint16_t g_overruns = 0;   // ticks that found the last step unfinished

ISR(TIMER1_COMPA_vect) {  // runs at 1 kHz
  if (++g_subTicks >= 10) {
    g_subTicks = 0;
    if (g_stepDue || g_inStep) {
      ++g_overruns;  // the previous step hasn't started or hasn't finished
    }
    g_stepDue = true;
  }
}

void setupTimer1() {
  noInterrupts();
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;
  OCR1A = 249;                          // 16 MHz / 64 / 1000 Hz - 1
  TCCR1B |= (1 << WGM12);               // CTC mode
  TCCR1B |= (1 << CS11) | (1 << CS10);  // prescaler 64
  TIMSK1 |= (1 << OCIE1A);              // interrupt on compare match A
  interrupts();
}

// ---------- 3. One control step ----------
constexpr uint8_t kTimingPin = 9;  // HIGH during the step, for the analyzer
uint16_t g_seq = 0;
uint16_t g_lastExecUs = 0;
uint16_t g_readErrors = 0;

void controlStep() {
  g_inStep = true;
  const uint32_t t0 = micros();
  digitalWrite(kTimingPin, HIGH);

  imu::Raw r{};
  if (!imu::read(r)) {
    ++g_readErrors;  // r stays all zeros; the Mac sees a zero row
  }

  uint16_t overruns;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { overruns = g_overruns; }

  Packet p{};
  p.type = kTypeImu;
  p.t_us = t0;
  p.data[0] = r.ax;
  p.data[1] = r.ay;
  p.data[2] = r.az;
  p.data[3] = r.gx;
  p.data[4] = r.gy;
  p.data[5] = r.gz;
  p.data[6] = static_cast<int16_t>(g_lastExecUs);  // previous step's time
  p.data[7] = static_cast<int16_t>(overruns + g_readErrors);
  finishPacket(p, g_seq++);
  Serial.write(reinterpret_cast<const uint8_t*>(&p), sizeof(p));

// //   Check the worst case time for IMU read
//   static uint16_t worstUs = 0;
//   static uint8_t count = 0;
//   if (g_lastExecUs > worstUs) 
//     worstUs = g_lastExecUs;
//   if (++count >= 100) { // only inside 1 second 
//     Serial.print(F("worst[us] "));
//     Serial.print(worstUs);
//     Serial.print(F("  overruns "));
//     Serial.println(overruns);
//     worstUs = 0;
//     count = 0;
// }

  digitalWrite(kTimingPin, LOW);
  g_lastExecUs = static_cast<uint16_t>(micros() - t0);
  g_inStep = false;
}

// ---------- 4. setup and loop ----------
void setup() {
  pinMode(kTimingPin, OUTPUT);
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(400000);             // try 100000 too (I2 card)
  Wire.setWireTimeout(3000, true);
  if (!imu::begin()) {
    // Text here is fine: the Mac's receiver skips anything that isn't a packet.
    Serial.println(F("IMU not found"));
    while (true) {
    }
  }
  setupTimer1();
}

void loop() {
  bool due = false;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    due = g_stepDue;
    g_stepDue = false;
  }
  if (due) {
    controlStep();
  }
}