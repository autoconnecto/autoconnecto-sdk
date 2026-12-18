#pragma once
// Compact SHA-256 for OTA checksums (Arduino-ESP32 3.x and 4.x).
// Avoids mbedtls public headers (removed in Arduino-ESP32 4.0) and Hash
// library include-path issues when compiling this SDK as a library.

#include <stddef.h>
#include <stdint.h>

struct AcSha256 {
  uint32_t state[8];
  uint64_t bitlen;
  uint8_t data[64];
  uint32_t datalen;
};

void acSha256Init(AcSha256* ctx);
void acSha256Update(AcSha256* ctx, const uint8_t* data, size_t len);
void acSha256Final(AcSha256* ctx, uint8_t hash[32]);
