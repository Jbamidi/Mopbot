#include "VL53L0X.h"
extern "C" {
unsigned bus_write_reg(uint8_t,const uint8_t*,unsigned);
unsigned bus_read_reg(uint8_t,uint8_t*,unsigned);
unsigned platform_fault(void);
void platform_bus_failed(void);
}
TwoWire Wire; /* zero-initialized, no global constructor/runtime needed */
void TwoWire::beginTransmission(uint8_t a) { address=a; tn=0; }
size_t TwoWire::write(uint8_t v) {
 if(tn>=sizeof(tx)) return 0;
 tx[tn++]=v; return 1;
}
uint8_t TwoWire::endTransmission() {
 if(platform_fault()) return 4;
 if(address!=0x29 || !tn) return 4;
 pointer=tx[0];
 if(tn>1 && !bus_write_reg(pointer,tx+1,tn-1)) {
  platform_bus_failed(); return 4;
 }
 /* Pointer-only call is deferred so requestFrom issues repeated START. */
 return 0;
}
uint8_t TwoWire::requestFrom(uint8_t a,uint8_t n) {
 ri=0; rn=0;
 if(platform_fault() || a!=0x29 || n>sizeof(rx)) return 0;
 if(!bus_read_reg(pointer,rx,n)) { platform_bus_failed(); return 0; }
 rn=n; return rn;
}
int TwoWire::read() { return ri<rn ? rx[ri++] : 0; }
extern "C" __attribute__((noinline)) unsigned tof_initialize(void) {
 VL53L0X sensor; /* constructor runs explicitly on stack, no startup constructors */
 sensor.setTimeout(500);
 if(!sensor.init(true) || platform_fault()) return 0;
 if(!sensor.setMeasurementTimingBudget(33000) || platform_fault()) return 0;
 sensor.startContinuous(0);
 return !platform_fault();
}
