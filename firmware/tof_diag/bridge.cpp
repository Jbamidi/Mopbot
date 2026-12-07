/* Runs the pinned Pololu VL53L0X driver over the diagnostic's I2C2 and records
   which step and register failed, so INIT failures can be told apart. */
#include "VL53L0X.h"
#include "Arduino.h"
#include "Wire.h"
extern "C" {
int bus_read(unsigned addr,uint8_t reg,uint8_t *data,unsigned n);
int bus_write(unsigned addr,uint8_t reg,const uint8_t *data,unsigned n);
extern uint8_t tof_step, tof_reg, tof_io_failed;
uint8_t tof_step, tof_reg, tof_io_failed;
}
TwoWire Wire;
void TwoWire::beginTransmission(uint8_t a) { address=a; tn=0; }
size_t TwoWire::write(uint8_t v) {
    if (tn>=sizeof(tx)) { tof_io_failed=1; return 0; }
    tx[tn++]=v;
    return 1;
}
uint8_t TwoWire::endTransmission() {
    if (tof_io_failed || !tn) return 4;
    tof_reg=pointer=tx[0];
    if (tn>1 && !bus_write(address,pointer,tx+1,tn-1)) { tof_io_failed=1; return 4; }
    return 0;
}
uint8_t TwoWire::requestFrom(uint8_t a,uint8_t n) {
    rn=ri=0;
    if (tof_io_failed || n>sizeof(rx)) return 0;
    if (!bus_read(a,pointer,rx,n)) { tof_io_failed=1; return 0; }
    rn=n;
    return n;
}
int TwoWire::read() { return ri<rn?rx[ri++]:0; }

extern "C" int tof_bring_up(unsigned address) {
    tof_io_failed=0; tof_reg=0;
    VL53L0X sensor;
    sensor.setTimeout(300);
    tof_step=1; if (!sensor.init(true) || tof_io_failed) return 0;
    tof_step=2; if (!sensor.setMeasurementTimingBudget(33000) || tof_io_failed) return 0;
    tof_step=3; sensor.setAddress((uint8_t)address);
    if (tof_io_failed || sensor.readReg(0xC0)!=0xEE) return 0;
    tof_step=4; sensor.startContinuous(100);
    return !tof_io_failed;
}
