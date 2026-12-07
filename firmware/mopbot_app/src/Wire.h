#pragma once
#include <stdint.h>
#include <stddef.h>
class TwoWire {
 uint8_t address,tx[64],rx[64],tn,rn,ri,pointer;
 public:
 void beginTransmission(uint8_t a);
 size_t write(uint8_t v);
 uint8_t endTransmission();
 uint8_t requestFrom(uint8_t a,uint8_t n);
 int read();
};
extern TwoWire Wire;
