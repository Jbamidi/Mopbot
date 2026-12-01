#ifndef MOPBOT_ROBOT_STATE_H
#define MOPBOT_ROBOT_STATE_H

#include <stdbool.h>
#include <stdint.h>
#include "differential_drive.h"

#define ROBOT_MAX_REQUEST_RPM 30.0f

typedef enum
{
  ROBOT_IDLE,
  ROBOT_DRIVING,
  ROBOT_CLEANING,
  ROBOT_FAULT
} robot_mode_t;
typedef enum
{
  ROBOT_FAULT_DRIVER = 1U,
  ROBOT_FAULT_ENCODER = 2U,
  ROBOT_FAULT_UART = 4U,
  ROBOT_FAULT_CONTROL = 8U,
  ROBOT_FAULT_INITIALIZATION = 16U,
  ROBOT_FAULT_BUMPER = 32U,
  ROBOT_FAULT_OBSTACLE = 64U,
  ROBOT_FAULT_SENSOR = 128U,
  ROBOT_FAULT_WATCHDOG = 256U,
  ROBOT_FAULT_CLIFF = 512U,
  ROBOT_FAULT_POWER = 1024U
} robot_fault_t;

typedef struct
{
  robot_mode_t mode;
  uint32_t faults;
  float left_rpm;
  float right_rpm;
  bool cleaning_requested;
} robot_state_t;

void robot_state_init(robot_state_t *robot);
bool robot_state_transition(robot_state_t *robot, robot_mode_t next_mode);
bool robot_state_request_wheels(robot_state_t *robot, float left_rpm, float right_rpm);
bool robot_state_request_motion(robot_state_t *robot, const drive_geometry_t *geometry, float linear_mps, float angular_radps, drive_wheel_request_t *applied);
bool robot_state_request_cleaning(robot_state_t *robot, bool enabled);
void robot_state_stop(robot_state_t *robot);
bool robot_state_trip_fault(robot_state_t *robot, uint32_t faults);
bool robot_state_clear_fault(robot_state_t *robot, bool sources_clear);
bool robot_state_motion_allowed(const robot_state_t *robot);
bool robot_state_cleaning_allowed(const robot_state_t *robot);
const char *robot_state_mode_name(robot_mode_t mode);

#endif
