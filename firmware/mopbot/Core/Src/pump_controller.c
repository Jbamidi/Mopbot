#include "pump_controller.h"
#include <math.h>
#include <stddef.h>
static bool pumping_allowed(const robot_state_t *robot, bool armed, const pump_feedback_t *feedback, uint32_t now_ms)
{
  if (robot == NULL || feedback == NULL || !armed || !robot_state_cleaning_allowed(robot) || !robot->cleaning_requested)
  {
    return false;
  }
  const bool forward_requested = isfinite(robot->left_rpm) && isfinite(robot->right_rpm) && robot->left_rpm > 0.0f && robot->right_rpm > 0.0f;
  if (!forward_requested || !feedback->valid)
  {
    return false;
  }
  const bool moving_forward = isfinite(feedback->left_rpm) && isfinite(feedback->right_rpm) && feedback->left_rpm >= 2.0f && feedback->right_rpm >= 2.0f;
  return moving_forward && (uint32_t)(now_ms - feedback->sample_ms) <= PUMP_FEEDBACK_MAX_AGE_MS;
}
void pump_controller_stop(pump_controller_t *pump)
{
  if (pump == NULL)
  {
    return;
  }
  *pump = (pump_controller_t){0};
}
bool pump_controller_start(pump_controller_t *pump, const robot_state_t *robot, bool armed, const pump_feedback_t *feedback, uint32_t percent, uint32_t duration_ms, uint32_t now_ms)
{
  if (pump == NULL || pump->active || percent == 0U || percent > PUMP_MAX_PERCENT || duration_ms == 0U || duration_ms > PUMP_MAX_DURATION_MS || !pumping_allowed(robot, armed, feedback, now_ms))
  {
    return false;
  }
  *pump = (pump_controller_t){
      .started_ms = now_ms, .duration_ms = duration_ms, .percent = percent, .active = true};
  return true;
}
uint32_t pump_controller_update(pump_controller_t *pump, const robot_state_t *robot, bool armed, const pump_feedback_t *feedback, uint32_t now_ms)
{
  if (pump == NULL)
  {
    return 0U;
  }
  if (!pump->active)
  {
    return 0U;
  }
  if (!pumping_allowed(robot, armed, feedback, now_ms) || (uint32_t)(now_ms - pump->started_ms) >= pump->duration_ms)
  {
    pump_controller_stop(pump);
    return 0U;
  }
  return pump->percent;
}
