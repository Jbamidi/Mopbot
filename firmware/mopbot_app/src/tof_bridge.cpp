#include "VL53L0X.h"
extern "C" {
int bus_read(unsigned,unsigned,uint8_t,uint8_t*,unsigned);
int bus_write(unsigned,unsigned,uint8_t,const uint8_t*,unsigned);
}
TwoWire Wire;
static unsigned failed;
void TwoWire::beginTransmission(uint8_t a) { address=a; tn=0; }
size_t TwoWire::write(uint8_t v) { if(tn>=sizeof(tx)) { failed=1; return 0; } tx[tn++]=v; return 1; }
uint8_t TwoWire::endTransmission() {
 if(failed || !tn) return 4;
 pointer=tx[0];
 if(tn>1 && !bus_write(1,address,pointer,tx+1,tn-1)) { failed=1; return 4; }
 return 0;
}
uint8_t TwoWire::requestFrom(uint8_t a,uint8_t n) {
 rn=ri=0;
 if(failed || n>sizeof(rx)) return 0;
 if(!bus_read(1,a,pointer,rx,n)) { failed=1; return 0; }
 rn=n; return n;
}
int TwoWire::read() { return ri<rn?rx[ri++]:0; }
extern "C" unsigned tof_initialize_at(unsigned address) {
 failed=0;
 VL53L0X sensor;
 sensor.setTimeout(300);
 if(!sensor.init(true) || failed) return 0;
 if(!sensor.setMeasurementTimingBudget(33000) || failed) return 0;
 sensor.setAddress((uint8_t)address);
 if(failed || sensor.readReg(0xC0)!=0xEE) return 0;
 sensor.startContinuous(100);
 return !failed;
}
