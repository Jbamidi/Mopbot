#include "app.h"
#include "bmi270_config.h"
extern void local_bus_enable(void);
extern void local_power(unsigned);
extern void tof_shutdown(unsigned,unsigned);
extern unsigned tof_initialize_at(unsigned address);
static unsigned mag_pending;
static uint32_t mag_started;
static int wr(unsigned a,uint8_t r,uint8_t v) {
 int ok=bus_write(0,a,r,&v,1); if(ok) platform_delay(2); return ok;
}
static int rd(unsigned a,uint8_t r,uint8_t *p,unsigned n) { return bus_read(0,a,r,p,n); }
static int bmi_init(void) {
 uint8_t id,check[4],power[2];
 if(!rd(0x68,0,&id,1) || id!=0x24) return 0;
 if(!wr(0x68,0x7C,0) || !wr(0x68,0x59,0)) return 0;
 platform_delay(2);
 for(unsigned o=0;o<sizeof(bmi270_config);o+=32) {
  unsigned word=o/2;
  if(!wr(0x68,0x5B,(uint8_t)(word&15)) || !wr(0x68,0x5C,(uint8_t)(word>>4)) ||
     !bus_write(0,0x68,0x5E,bmi270_config+o,32)) return 0;
  platform_delay(1);
 }
 if(!wr(0x68,0x59,1)) return 0;
 platform_delay(100);
 if(!rd(0x68,0x21,&id,1) || id!=1) return 0;
 if(!wr(0x68,0x40,0xA8) || !wr(0x68,0x41,1) || !wr(0x68,0x42,0xA8) ||
    !wr(0x68,0x43,2) || !wr(0x68,0x7C,2) || !wr(0x68,0x7D,0x0E)) return 0;
 platform_delay(100);
 if(!rd(0x68,0x40,check,4) || !rd(0x68,0x7C,power,2) || !rd(0x68,2,&id,1)) return 0;
 return !id && check[0]==0xA8 && check[1]==1 && check[2]==0xA8 && check[3]==2 && power[0]==2 && power[1]==0x0E;
}
static int mag_init(void) {
 uint8_t v;
 if(!rd(0x30,0x2F,&v,1) || v!=0x30 || !rd(0x30,8,&v,1) || !(v&16)) return 0;
 if(!wr(0x30,0x0A,0) || !wr(0x30,0x0B,0) || !wr(0x30,9,8)) return 0;
 platform_delay(10); return wr(0x30,9,0x20);
}
int sensors_initialize(void) {
 platform_stop(); app.ready=0;
 mag_pending=0;
 sensors.tof_ok=sensors.imu_ok=sensors.mag_ok=0;
 for(unsigned i=0;i<3;++i) { tof_shutdown(i,0); sensors.tof_valid[i]=0; }
 local_power(0); platform_delay(50); local_power(1); platform_delay(20); local_bus_enable();
 app.init_stage=1;
 if(!bmi_init()) { control_fault(F_INIT|F_IMU); return 0; }
 sensors.imu_ok=1; app.init_stage=2;
 if(!mag_init()) { control_fault(F_INIT|F_MAG); return 0; }
 sensors.mag_ok=1;
 for(unsigned i=0;i<3;++i) {
  app.init_stage=3+i; tof_shutdown(i,1); platform_delay(20);
  if(!tof_initialize_at(0x2A+i)) { control_fault(F_INIT|F_TOF); return 0; }
 }
 sensors.tof_ok=1; app.init_stage=6; app.ready=1; return 1;
}
static int32_t s16(const uint8_t *p) { return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)); }
static void bmi_sample(void) {
 uint8_t flags,d[15],error;
 if(!rd(0x68,3,&flags,1)) { sensors.imu_ok=0; return; }
 if((flags&0xC0)!=0xC0) return;
 if(!rd(0x68,0x0C,d,15) || !rd(0x68,2,&error,1) || error) { sensors.imu_ok=0; control_fault(F_IMU); return; }
 for(unsigned i=0;i<3;++i) { sensors.accel[i]=s16(d+2*i); sensors.gyro[i]=s16(d+6+2*i); }
 sensors.imu_tick=platform_now(); sensors.imu_ok=1;
}
static void mag_sample(void) {
 uint8_t flags,d[7]; uint32_t now=platform_now();
 if(!mag_pending) {
  if(!wr(0x30,9,0x21)) { sensors.mag_ok=0; return; }
  mag_pending=1; mag_started=now; return;
 }
 if(!rd(0x30,8,&flags,1)) { sensors.mag_ok=0; return; }
 if(!(flags&1)) { if(now-mag_started>100) { sensors.mag_ok=0; control_fault(F_MAG); } return; }
 if(!rd(0x30,0,d,7)) { sensors.mag_ok=0; return; }
 sensors.mag[0]=(int32_t)(((uint32_t)d[0]<<10)|((uint32_t)d[1]<<2)|(d[6]>>6))-131072;
 sensors.mag[1]=(int32_t)(((uint32_t)d[2]<<10)|((uint32_t)d[3]<<2)|((d[6]>>4)&3))-131072;
 sensors.mag[2]=(int32_t)(((uint32_t)d[4]<<10)|((uint32_t)d[5]<<2)|((d[6]>>2)&3))-131072;
 sensors.mag_tick=now; sensors.mag_ok=1; mag_pending=0;
}
static void tof_sample(unsigned i) {
 uint8_t ready,d[12],clear=1;
 if(!bus_read(1,0x2A+i,0x13,&ready,1)) { sensors.tof_valid[i]=0; return; }
 if(!(ready&7)) return;
 if(!bus_read(1,0x2A+i,0x14,d,12) || !bus_write(1,0x2A+i,0x0B,&clear,1)) { sensors.tof_valid[i]=0; return; }
 sensors.tof_mm[i]=((uint32_t)d[10]<<8)|d[11]; sensors.tof_status[i]=(d[0]>>3)&15;
 sensors.tof_valid[i]=sensors.tof_status[i]==11 && sensors.tof_mm[i]>0 && sensors.tof_mm[i]<2000;
 sensors.tof_tick[i]=platform_now();
}
void sensors_task(void) {
 static uint32_t last; static unsigned task;
 if(!app.ready || app.fault || platform_now()-last<5) return;
 last=platform_now();
 if(task<3) tof_sample(task);
 else if(task==3) bmi_sample();
 else mag_sample();
 task=(task+1)%5;
}
