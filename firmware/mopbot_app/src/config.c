#include "app.h"
#include <stddef.h>
Config cfg;
#define KEY(n,lo,hi,v) {#n,lo,hi,v,offsetof(Config,n)}
const ConfigKey config_keys[]={
 KEY(speed,20,120,60),KEY(turn_speed,20,80,40),KEY(pump,0,500,200),
 KEY(max_duty,100,600,350),KEY(obstacle_mm,120,800,250),KEY(side_mm,70,400,130),
 KEY(turn_ms,200,2000,800),KEY(battery_stop,9000,11500,10000),
 KEY(reference_mv,3000,3500,3370),KEY(cpr,500,30000,8384),
 KEY(wheel_um,40000,120000,80000),KEY(track_mm,100,400,200),
 KEY(left_motor_sign,-1,1,-1),KEY(right_motor_sign,-1,1,1),
 KEY(left_encoder_sign,-1,1,-1),KEY(right_encoder_sign,-1,1,1),
 KEY(kp,0,10,2),KEY(ki,0,10,1),KEY(feedforward,0,10,4),KEY(accel,20,500,100),
 KEY(cliff_ratio,10,90,40),KEY(cliff_min_delta,20,1500,100),
 KEY(floor_left,0,4095,0),KEY(floor_right,0,4095,0),
 KEY(stall_ms,300,3000,1200),KEY(tilt_raw,2000,8000,4200)
};
const unsigned config_count=sizeof(config_keys)/sizeof(config_keys[0]);
int32_t config_get(unsigned id) {
 return id<config_count?*(int32_t *)((uint8_t *)&cfg+config_keys[id].offset):0;
}
int config_set(unsigned id,int32_t v) {
 if(id>=config_count || v<config_keys[id].minimum || v>config_keys[id].maximum) return 0;
 if(id>=12 && id<=15 && v==0) return 0;
 *(int32_t *)((uint8_t *)&cfg+config_keys[id].offset)=v; return 1;
}
void config_defaults(void) { for(unsigned i=0;i<config_count;++i) config_set(i,config_keys[i].initial); }
