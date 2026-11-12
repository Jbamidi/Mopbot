#ifndef MOPBOT_DRIVE_CONTROLLER_H
#define MOPBOT_DRIVE_CONTROLLER_H

#include "robot_state.h"
#include "speed_controller.h"

typedef struct
{
  float left_rpm;
  float right_rpm;
  uint32_t sample_ms;
  uint32_t elapsed_ms;
  bool valid;
} drive_feedback_t;

typedef struct
{
  float left_percent;
  float right_percent;
  bool enabled;
} drive_output_t;

typedef struct
{
  speed_controller_t left;
  speed_controller_t right;
  uint32_t previous_sample_ms;
  bool has_sample;
  bool configured;
} drive_controller_t;

bool drive_controller_init(drive_controller_t *controller, float kp, float ki, float max_percent);
void drive_controller_reset(drive_controller_t *controller);
bool drive_controller_update(drive_controller_t *controller, robot_state_t *robot, const drive_feedback_t *feedback, uint32_t now_ms, drive_output_t *output);

#endif
