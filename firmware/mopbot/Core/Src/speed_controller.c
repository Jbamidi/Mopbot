#include "speed_controller.h"
#include <math.h>
#include <stddef.h>

bool speed_controller_init(speed_controller_t *controller, float kp, float ki, float max_percent)
{
  if (controller == NULL)
  {
    return false;
  }
  *controller = (speed_controller_t){0};
  if (!isfinite(kp) || !isfinite(ki) || !isfinite(max_percent) || kp < 0.0f || ki < 0.0f || max_percent <= 0.0f || max_percent > 100.0f)
  {
    return false;
  }
  controller->kp = kp;
  controller->ki = ki;
  controller->max_percent = max_percent;
  return true;
}

void speed_controller_reset(speed_controller_t *controller)
{
  if (controller == NULL)
  {
    return;
  }
  controller->integral = 0.0f;
  controller->direction = 0;
}

bool speed_controller_update(speed_controller_t *controller, float target_rpm, float measured_rpm, uint32_t elapsed_ms, float *signed_percent)
{
  if (signed_percent == NULL)
  {
    return false;
  }
  *signed_percent = 0.0f;
  if (controller == NULL || !isfinite(target_rpm) || !isfinite(measured_rpm) || elapsed_ms == 0U || elapsed_ms > 250U)
  {
    speed_controller_reset(controller);
    return false;
  }
  if (!isfinite(controller->kp) || !isfinite(controller->ki) || !isfinite(controller->max_percent) || !isfinite(controller->integral) || controller->kp < 0.0f || controller->ki < 0.0f || controller->max_percent <= 0.0f || controller->max_percent > 100.0f)
  {
    speed_controller_reset(controller);
    return false;
  }
  if (target_rpm == 0.0f)
  {
    speed_controller_reset(controller);
    return true;
  }
  int32_t direction;
  if (target_rpm > 0.0f)
  {
    direction = 1;
  }
  else
  {
    direction = -1;
  }
  if (direction != controller->direction)
  {
    speed_controller_reset(controller);
    controller->direction = direction;
  }
  const float error = (target_rpm - measured_rpm) * (float)direction;
  const float proportional = controller->kp * error;
  float candidate_integral = controller->integral + controller->ki * error * ((float)elapsed_ms / 1000.0f);
  if (!isfinite(proportional) || !isfinite(candidate_integral))
  {
    speed_controller_reset(controller);
    return false;
  }
  if (candidate_integral < 0.0f)
  {
    candidate_integral = 0.0f;
  }
  else if (candidate_integral > controller->max_percent)
  {
    candidate_integral = controller->max_percent;
  }
  const float candidate_output = proportional + candidate_integral;
  if (!isfinite(candidate_output))
  {
    speed_controller_reset(controller);
    return false;
  }
  if ((candidate_output > controller->max_percent && error > 0.0f) || (candidate_output < 0.0f && error < 0.0f))
  {
    candidate_integral = controller->integral;
  }
  controller->integral = candidate_integral;
  float output = proportional + controller->integral;
  if (output < 0.0f)
  {
    output = 0.0f;
  }
  else if (output > controller->max_percent)
  {
    output = controller->max_percent;
  }
  *signed_percent = output * (float)direction;
  return true;
}
