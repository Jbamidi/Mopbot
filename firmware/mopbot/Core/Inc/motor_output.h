#ifndef MOPBOT_MOTOR_OUTPUT_H
#define MOPBOT_MOTOR_OUTPUT_H

#include <stdbool.h>
#include <stdint.h>

#define MOTOR_DRIVER_WAKE_MS 5U
#define MOTOR_PAIR_COMMAND_TIMEOUT_MS 300U

typedef enum
{
  MOTOR_LEFT,
  MOTOR_RIGHT
} motor_side_t;

bool motor_output_init(void);
bool motor_output_arm(uint32_t now_ms);
bool motor_output_run(motor_side_t side, int32_t signed_percent, uint32_t duration_ms, uint32_t now_ms);
bool motor_output_set_percent(int32_t signed_percent, uint32_t now_ms);
bool motor_output_run_pair(int32_t left_percent, int32_t right_percent, uint32_t duration_ms, uint32_t now_ms);
bool motor_output_refresh_pair(uint32_t now_ms);
bool motor_output_set_pair(int32_t left_percent, int32_t right_percent, uint32_t now_ms);
bool motor_output_set_pump(uint32_t percent, uint32_t now_ms);
void motor_output_stop(void);
void motor_output_poll(uint32_t now_ms);
bool motor_output_fault_active(void);
bool motor_output_is_armed(void);

#endif
