// (win.h)
#pragma once
#include <stdint.h>
typedef uint32_t CC_LONG;
struct CC_SHA256_CTX {
  void *alg, *hash;
};
int CC_SHA256_Init(CC_SHA256_CTX* c);
int CC_SHA256_Update(CC_SHA256_CTX* c, const void* p, CC_LONG n);
int CC_SHA256_Final(uint8_t* sum, CC_SHA256_CTX* c);
uint8_t* CC_SHA256(const void* p, CC_LONG n, uint8_t* sum);
