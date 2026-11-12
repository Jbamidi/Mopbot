#ifndef MOPBOT_ENCODER_H
#define MOPBOT_ENCODER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
  ENCODER_OK,
  ENCODER_NOT_CONFIGURED,
  ENCODER_FIRST_SAMPLE,
  ENCODER_INVALID_SAMPLE,
  ENCODER_AMBIGUOUS_DELTA
} encoder_status_t;

typedef struct
{
  uint32_t counts_per_wheel_revolution;
  int32_t forward_sign;
  uint32_t counter_bits;
  uint32_t previous_count;
  uint32_t previous_time_ms;
  bool has_previous_sample;
} encoder_t;

typedef struct
{
  int32_t delta_counts;
  uint32_t elapsed_ms;
  float rpm;
} encoder_measurement_t;

encoder_status_t encoder_init(encoder_t *encoder, uint32_t counts_per_wheel_revolution, int32_t forward_sign, uint32_t counter_bits);
encoder_status_t encoder_update(encoder_t *encoder, uint32_t count, uint32_t now_ms, encoder_measurement_t *measurement);

#endif
