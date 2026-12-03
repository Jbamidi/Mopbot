#ifndef MOPBOT_ROBOT_CONTROL_H
#define MOPBOT_ROBOT_CONTROL_H

#include "robot_state.h"
#include "motor_output.h"

void robot_control_init(void);
void robot_control_poll(uint32_t now_ms);
bool robot_control_start_demo(uint32_t now_ms);
bool robot_control_demo_active(void);
bool robot_control_demo_reversing(void);
bool robot_control_arm(uint32_t now_ms);
bool robot_control_begin_test(motor_side_t side, int32_t signed_percent, uint32_t duration_ms, uint32_t now_ms);
bool robot_control_request_speed(motor_side_t side, float target_rpm);
bool robot_control_request_drive_speed(float left_rpm, float right_rpm);
bool robot_control_set_percent(int32_t signed_percent, uint32_t now_ms);
bool robot_control_begin_drive_test(int32_t left_percent, int32_t right_percent, uint32_t duration_ms, uint32_t now_ms);
bool robot_control_set_drive_percent(int32_t left_percent, int32_t right_percent, uint32_t now_ms);
bool robot_control_begin_pump_test(uint32_t percent, uint32_t duration_ms, uint32_t now_ms);
void robot_control_stop_pump(uint32_t now_ms);
void robot_control_stop(void);
void robot_control_trip_fault(robot_fault_t fault);
bool robot_control_clear_fault(bool software_sources_clear, uint32_t now_ms);
bool robot_control_is_armed(void);
robot_state_t robot_control_snapshot(void);

#endif
