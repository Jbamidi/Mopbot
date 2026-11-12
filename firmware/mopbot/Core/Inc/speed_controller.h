#ifndef MOPBOT_SPEED_CONTROLLER_H
#define MOPBOT_SPEED_CONTROLLER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
  float kp;
  float ki;
  float max_percent;
  float integral;
  int32_t direction;
} speed_controller_t;

bool speed_controller_init(speed_controller_t *controller, float kp, float ki, float max_percent);
void speed_controller_reset(speed_controller_t *controller);
bool speed_controller_update(speed_controller_t *controller, float target_rpm, float measured_rpm, uint32_t elapsed_ms, float *signed_percent);

#endif
