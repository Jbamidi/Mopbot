#pragma once
#include <stdint.h>
#include <stddef.h>
enum { BOOT, IDLE, CLEAN, OBSTACLE_STOP, TURN, PAUSED, MANUAL, FAULT, CALIBRATING };
enum { F_LINK=1, F_DRIVER=2, F_CLIFF=4, F_BATTERY=8, F_TOF=16,
 F_IMU=32, F_MAG=64, F_ADC=128, F_CONTROL=256, F_STALL=512,
 F_TILT=1024, F_RX=2048, F_BLOCKED=4096, F_INIT=8192 };
enum { OP_HEARTBEAT, OP_STOP, OP_START, OP_CLEAR, OP_MANUAL,
 OP_SET, OP_CONFIG, OP_CALIBRATE, OP_REINITIALIZE };
typedef struct {
 int32_t speed,turn_speed,pump,max_duty,obstacle_mm,side_mm,turn_ms;
 int32_t battery_stop,reference_mv,cpr,wheel_um,track_mm;
 int32_t left_motor_sign,right_motor_sign,left_encoder_sign,right_encoder_sign;
 int32_t kp,ki,feedforward,accel,cliff_ratio,cliff_min_delta;
 int32_t floor_left,floor_right,stall_ms,tilt_raw;
} Config;
typedef struct {
 const char *name; int32_t minimum,maximum,initial; size_t offset;
} ConfigKey;
extern const ConfigKey config_keys[];
extern const unsigned config_count;
extern Config cfg;
typedef struct {
 uint32_t now,adc_tick,cliff_tick,imu_tick,mag_tick,tof_tick[3];
 int32_t battery_mv,current_ma[3],adc[6];
 int32_t cliff_off[2],cliff_on[2],cliff_delta[2];
 int32_t accel[3],gyro[3],mag[3],tof_mm[3];
 uint32_t tof_status[3],tof_valid[3],bumper,start,start_raw,fault_pins;
 int32_t encoder[2],speed[2];
 uint32_t imu_ok,mag_ok,adc_ok,tof_ok,cliff_ok;
} Sensors;
typedef struct {
 volatile uint32_t fault,stop_request,active,heartbeat_tick,control_tick;
 uint32_t magic,state,ready,last_seq,have_seq,heartbeat_seen;
 uint32_t state_tick,manual_tick,last_step,last_telemetry,boot_ms;
 uint32_t turn_attempts,bumper_latched,start_armed;
 int32_t turn_direction,manual_left,manual_right,manual_pump;
 int32_t targets[2],duties[3],integral[2],ramped[2];
 uint32_t stall_tick[2],rx_errors,tx_drops,init_stage,ack_seq,ack_ok,ack_error;
 uint32_t config_pending,reinit_request,cal_count;
 int32_t cal_sum[2];
} App;
extern volatile uint32_t clock_ms;
extern App app;
extern Sensors sensors;
void config_defaults(void);
int config_set(unsigned id,int32_t value);
int32_t config_get(unsigned id);
void control_init(void);
void control_step(uint32_t now);
unsigned control_command(uint32_t seq,unsigned op,int32_t a,int32_t b,int32_t c);
unsigned control_can_start(uint32_t now);
unsigned control_blockers(uint32_t now);
void control_fault(uint32_t bits);
void platform_stop(void);
void platform_apply(int32_t left,int32_t right,int32_t pump);
void platform_init(void);
void platform_background(void);
void platform_delay(uint32_t ms);
void platform_watchdog(void);
uint32_t platform_now(void);
void platform_adc_task(void);
void platform_inputs_task(void);
void platform_encoder_task(void);
int bus_write(unsigned bus,unsigned address,uint8_t reg,const uint8_t *p,unsigned n);
int bus_read(unsigned bus,unsigned address,uint8_t reg,uint8_t *p,unsigned n);
int sensors_initialize(void);
void sensors_task(void);
void protocol_poll(void);
void protocol_telemetry(void);
void protocol_config(void);
int uart_read(void);
int uart_send(const char *p,unsigned n);
void protocol_byte(uint8_t value);
