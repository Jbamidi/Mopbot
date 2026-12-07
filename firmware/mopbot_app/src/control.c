#include "app.h"
App app;
Sensors sensors;
static int32_t absolute(int32_t x) { return x<0?-x:x; }
static int32_t clamp(int32_t x,int32_t limit) { return x>limit?limit:(x< -limit?-limit:x); }
static int running(void) { return app.state==CLEAN || app.state==OBSTACLE_STOP || app.state==TURN || app.state==MANUAL; }
static void zero(void) {
 app.targets[0]=app.targets[1]=0; app.ramped[0]=app.ramped[1]=0;
 app.integral[0]=app.integral[1]=0;
 app.duties[0]=app.duties[1]=app.duties[2]=0;
 app.stall_tick[0]=app.stall_tick[1]=platform_now();
 platform_stop();
}
void control_fault(uint32_t bits) { app.fault|=bits; app.state=FAULT; zero(); }
static void state(unsigned s,uint32_t now) { app.state=s; app.state_tick=now; }
static uint32_t health(uint32_t now) {
 uint32_t f=0;
 if(!sensors.adc_ok || now-sensors.adc_tick>100) f|=F_ADC;
 if(sensors.battery_mv<cfg.battery_stop) f|=F_BATTERY;
 if(!sensors.tof_ok) f|=F_TOF;
 for(unsigned i=0;i<3;++i) if(!sensors.tof_valid[i] || now-sensors.tof_tick[i]>500) f|=F_TOF;
 if(!sensors.imu_ok || now-sensors.imu_tick>250) f|=F_IMU;
 if(!sensors.mag_ok || now-sensors.mag_tick>500) f|=F_MAG;
 if(absolute(sensors.accel[0])>cfg.tilt_raw || absolute(sensors.accel[1])>cfg.tilt_raw || sensors.accel[2]<4000) f|=F_TILT;
 if(!app.heartbeat_seen || now-app.heartbeat_tick>750) f|=F_LINK;
 if(!sensors.cliff_ok || now-sensors.cliff_tick>100) f|=F_CLIFF;
 if(cfg.floor_left<cfg.cliff_min_delta || cfg.floor_right<cfg.cliff_min_delta) f|=F_CLIFF;
 if(sensors.cliff_delta[0]*100<cfg.floor_left*cfg.cliff_ratio ||
    sensors.cliff_delta[1]*100<cfg.floor_right*cfg.cliff_ratio) f|=F_CLIFF;
 if(sensors.fault_pins!=7) f|=F_DRIVER;
 return f;
}
unsigned control_can_start(uint32_t now) {
 return app.ready && !app.fault && !health(now) && !sensors.bumper && !sensors.start && !sensors.start_raw;
}
unsigned control_blockers(uint32_t now) {
 return health(now)|(!app.ready?F_INIT:0)|(sensors.bumper?F_BLOCKED:0)|(sensors.start?16384u:0);
}
void control_init(void) {
 app=(App){0}; sensors=(Sensors){0}; app.magic=0x4D4F5058;
 app.state=BOOT; app.turn_direction=1; config_defaults(); platform_stop();
}
unsigned control_command(uint32_t seq,unsigned op,int32_t a,int32_t b,int32_t c) {
 uint32_t now=platform_now();
 if(app.have_seq && (int32_t)(seq-app.last_seq)<=0) return 1;
 app.last_seq=seq; app.have_seq=1;
 if(op==OP_HEARTBEAT) { app.heartbeat_tick=now; app.heartbeat_seen=1; return 0; }
 if(op==OP_STOP) { app.stop_request=0; app.heartbeat_seen=0; zero(); if(!app.fault) state(PAUSED,now); return 0; }
 if(op==OP_START) {
  if(app.state!=IDLE && app.state!=PAUSED) return 2;
  if(!control_can_start(now)) return 3;
  app.turn_attempts=0; state(CLEAN,now); return 0;
 }
 if(op==OP_CLEAR) {
  zero();
  /* Sensor reinit is explicit; clear cannot revive missing/stale sensors. */
  uint32_t h=health(now);
  /* Floor calibration missing can be repaired while idle; not a reason to retain an unrelated fault. */
  h&=~F_CLIFF;
  if(!app.ready || h || sensors.bumper || sensors.start) return 4;
  app.fault=0; app.state=IDLE; return 0;
 }
 if(op==OP_MANUAL) {
  if(app.state!=MANUAL && app.state!=IDLE && app.state!=PAUSED) return 2;
  if(!control_can_start(now)) return 3;
  if(a < -cfg.speed || a > cfg.speed || b < -cfg.speed || b > cfg.speed || c!=0) return 5;
  app.manual_left=a; app.manual_right=b; app.manual_pump=0; app.manual_tick=now;
  state(MANUAL,now); return 0;
 }
 if(op==OP_SET) {
  if(running() || app.state==CALIBRATING || app.state==BOOT) return 2;
  if(!config_set((unsigned)a,b)) return 5;
  app.config_pending=1; return 0;
 }
 if(op==OP_CONFIG) { app.config_pending=1; return 0; }
 if(op==OP_CALIBRATE) {
  if((app.state!=IDLE && app.state!=PAUSED) || !app.ready || app.fault ||
     !app.heartbeat_seen || now-app.heartbeat_tick>750 || !sensors.cliff_ok) return 3;
  zero(); app.cal_count=0; app.cal_sum[0]=app.cal_sum[1]=0; state(CALIBRATING,now); return 0;
 }
 if(op==OP_REINITIALIZE) {
  if(running() || app.state==CALIBRATING) return 2;
  zero(); app.reinit_request=1; return 0;
 }
 return 5;
}
void control_step(uint32_t now) {
 uint32_t dt=now-app.last_step; if(dt>100) dt=100; app.last_step=now;
 if(app.stop_request) { app.stop_request=0; app.heartbeat_seen=0; zero(); if(!app.fault) state(PAUSED,now); }
 if(app.fault) { state(FAULT,now); zero(); return; }
 /* J17 requires a release followed by a fresh debounced press. */
 if(!sensors.start && !sensors.start_raw) app.start_armed=1;
 else if(app.start_armed && sensors.start) {
  app.start_armed=0;
  if(running() || app.state==CALIBRATING) { zero(); state(PAUSED,now); }
  else if((app.state==IDLE || app.state==PAUSED) && app.ready) {
   /* The held start input is allowed for this edge, never for UART-start. */
   if(!health(now) && !sensors.bumper) { app.turn_attempts=0; state(CLEAN,now); }
  }
 }
 if(app.state==CALIBRATING) {
  zero();
  if(!app.heartbeat_seen || now-app.heartbeat_tick>750 || !sensors.cliff_ok) { control_fault(F_LINK); return; }
  if(now-app.state_tick>=1500) {
   if(app.cal_count<20 || app.cal_sum[0]/(int32_t)app.cal_count<cfg.cliff_min_delta ||
      app.cal_sum[1]/(int32_t)app.cal_count<cfg.cliff_min_delta) { state(IDLE,now); return; }
   cfg.floor_left=app.cal_sum[0]/(int32_t)app.cal_count;
   cfg.floor_right=app.cal_sum[1]/(int32_t)app.cal_count;
   app.config_pending=1; state(IDLE,now);
  }
  return;
 }
 if(!running()) { zero(); return; }
 uint32_t h=health(now); if(h) { control_fault(h); return; }
 if(app.state==MANUAL && now-app.manual_tick>250) { zero(); state(PAUSED,now); return; }
 if(app.state==MANUAL && (sensors.bumper || app.bumper_latched)) { zero(); state(PAUSED,now); app.bumper_latched=0; return; }
 int blocked=sensors.tof_mm[1]<cfg.obstacle_mm || sensors.tof_mm[0]<cfg.side_mm || sensors.tof_mm[2]<cfg.side_mm;
 if(app.state==CLEAN && (blocked || sensors.bumper || app.bumper_latched)) {
  zero();
  app.turn_direction=(sensors.bumper&1)?-1:((sensors.bumper&2)?1:(sensors.tof_mm[0]>=sensors.tof_mm[2]?1:-1));
  app.bumper_latched=0; state(OBSTACLE_STOP,now);
 }
 if(app.state==OBSTACLE_STOP) {
  zero();
  if(sensors.bumper) { if(now-app.state_tick>3000) control_fault(F_BLOCKED); return; }
  if(now-app.state_tick>=200) {
   if(++app.turn_attempts>4) { control_fault(F_BLOCKED); return; }
   state(TURN,now);
  } else return;
 }
 if(app.state==TURN && (sensors.bumper || app.bumper_latched)) {
  app.bumper_latched=0; zero(); state(OBSTACLE_STOP,now); return;
 }
 if(app.state==TURN && now-app.state_tick>=(uint32_t)cfg.turn_ms) {
  zero();
  if(blocked) state(OBSTACLE_STOP,now);
  else { app.turn_attempts=0; state(CLEAN,now); }
  return;
 }
 if(app.state==CLEAN) app.targets[0]=app.targets[1]=cfg.speed;
 else if(app.state==TURN) { app.targets[0]=-app.turn_direction*cfg.turn_speed; app.targets[1]=app.turn_direction*cfg.turn_speed; }
 else if(app.state==MANUAL) { app.targets[0]=app.manual_left; app.targets[1]=app.manual_right; }
 else { zero(); return; }
 for(unsigned i=0;i<2;++i) {
  int32_t step=cfg.accel*(int32_t)dt/1000; if(step<1) step=1;
  int32_t d=app.targets[i]-app.ramped[i]; app.ramped[i]+=clamp(d,step);
  int32_t target=app.ramped[i];
  if(!target) { app.duties[i]=0; app.integral[i]=0; app.stall_tick[i]=now; continue; }
  int32_t sign=target>0?1:-1;
  int32_t error=absolute(target)-sign*sensors.speed[i];
  int32_t base=absolute(target)*cfg.feedforward+error*cfg.kp;
  int32_t candidate=clamp(app.integral[i]+error*(int32_t)dt,200000);
  int32_t effort=base+candidate*cfg.ki/1000;
  if(effort>=0 && effort<=cfg.max_duty) app.integral[i]=candidate;
  if(effort<0) effort=0;
  if(effort>cfg.max_duty) effort=cfg.max_duty;
  app.duties[i]=sign*effort;
  if(absolute(sensors.speed[i])>=5 || effort<150) app.stall_tick[i]=now;
  else if(now-app.stall_tick[i]>(uint32_t)cfg.stall_ms) { control_fault(F_STALL); return; }
 }
 app.duties[2]=(app.state==CLEAN && sensors.speed[0]>=10 && sensors.speed[1]>=10)?cfg.pump:0;
 platform_apply(app.duties[0],app.duties[1],app.duties[2]);
 app.control_tick=now;
}
