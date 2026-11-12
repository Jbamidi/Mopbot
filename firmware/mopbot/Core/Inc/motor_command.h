#ifndef MOPBOT_MOTOR_COMMAND_H
#define MOPBOT_MOTOR_COMMAND_H

#include "motor_output.h"

#define MOTOR_SPEED_TEST_MAX_RPM 30U

typedef struct
{
  motor_side_t side;
  uint32_t target_rpm;
} motor_speed_command_t;

bool motor_speed_command_parse(const char *text, motor_speed_command_t *command);

typedef struct
{
  int32_t left_rpm;
  int32_t right_rpm;
} motor_drive_command_t;

bool motor_drive_command_parse(const char *text, motor_drive_command_t *command);

#endif
