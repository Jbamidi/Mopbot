#ifndef MOPBOT_PUMP_CONTROLLER_H
#define MOPBOT_PUMP_CONTROLLER_H
#include "robot_state.h"
#define PUMP_MAX_PERCENT 30U
#define PUMP_MAX_DURATION_MS 500U
#define PUMP_FEEDBACK_MAX_AGE_MS 150U
typedef struct
{
  float left_rpm;
  float right_rpm;
  uint32_t sample_ms;
  bool valid;
} pump_feedback_t;
typedef struct
{
  uint32_t started_ms;
  uint32_t duration_ms;
  uint32_t percent;
  bool active;
} pump_controller_t;
void pump_controller_stop(pump_controller_t *pump);
bool pump_controller_start(pump_controller_t *pump, const robot_state_t *robot, bool armed, const pump_feedback_t *feedback, uint32_t percent, uint32_t duration_ms, uint32_t now_ms);
uint32_t pump_controller_update(pump_controller_t *pump, const robot_state_t *robot, bool armed, const pump_feedback_t *feedback, uint32_t now_ms);
#endif
