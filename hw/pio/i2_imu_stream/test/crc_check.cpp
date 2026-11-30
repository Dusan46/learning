#include <cstdio>
#include "packet.h"
int main() {
  const char s[] = "123456789";
  std::printf("%04X\n", crc16(reinterpret_cast<const uint8_t*>(s), 9));
}