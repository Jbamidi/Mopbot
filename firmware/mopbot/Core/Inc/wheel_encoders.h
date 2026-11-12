#ifndef MOPBOT_WHEEL_ENCODERS_H
#define MOPBOT_WHEEL_ENCODERS_H

#include "encoder.h"

typedef struct
{
  uint32_t sample_ms;
  encoder_status_t left_status;
  encoder_status_t right_status;
  encoder_measurement_t left;
  encoder_measurement_t right;
} wheel_encoder_snapshot_t;

bool wheel_encoders_init(void);
bool wheel_encoders_set_signs(int32_t left_sign, int32_t right_sign);
void wheel_encoders_sample(uint32_t now_ms);
wheel_encoder_snapshot_t wheel_encoders_snapshot(void);

#endif
