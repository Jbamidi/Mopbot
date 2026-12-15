#include "encoder.h"
#include <stddef.h>

static bool encoder_config_valid(const encoder_t *encoder)
{
  return encoder->counts_per_wheel_revolution != 0U && (encoder->forward_sign == 1 || encoder->forward_sign == -1) && (encoder->counter_bits == 16U || encoder->counter_bits == 32U);
}

encoder_status_t encoder_init(encoder_t *encoder, uint32_t counts_per_wheel_revolution, int32_t forward_sign, uint32_t counter_bits)
{
  if (encoder == NULL)
  {
    return ENCODER_INVALID_SAMPLE;
  }
  *encoder = (encoder_t){.counts_per_wheel_revolution = counts_per_wheel_revolution,
                         .forward_sign = forward_sign,
                         .counter_bits = counter_bits};
  if (encoder_config_valid(encoder))
  {
    return ENCODER_OK;
  }
  return ENCODER_NOT_CONFIGURED;
}

encoder_status_t encoder_update(encoder_t *encoder, uint32_t count, uint32_t now_ms, encoder_measurement_t *measurement)
{
  if (measurement == NULL)
  {
    return ENCODER_INVALID_SAMPLE;
  }
  *measurement = (encoder_measurement_t){0};
  if (encoder == NULL)
  {
    return ENCODER_INVALID_SAMPLE;
  }
  if (!encoder_config_valid(encoder))
  {
    return ENCODER_NOT_CONFIGURED;
  }
  if (encoder->counter_bits == 16U && count > UINT16_MAX)
  {
    return ENCODER_INVALID_SAMPLE;
  }
  if (!encoder->has_previous_sample)
  {
    encoder->previous_count = count;
    encoder->previous_time_ms = now_ms;
    encoder->has_previous_sample = true;
    return ENCODER_FIRST_SAMPLE;
  }
  const uint32_t elapsed_ms = now_ms - encoder->previous_time_ms;
  if (elapsed_ms == 0U || elapsed_ms > INT32_MAX)
  {
    return ENCODER_INVALID_SAMPLE;
  }
  const uint64_t modulus = UINT64_C(1) << encoder->counter_bits;
  const uint64_t half_range = modulus / 2U;
  const uint64_t raw_delta = ((uint64_t)count + modulus - encoder->previous_count) % modulus;
  encoder->previous_count = count;
  encoder->previous_time_ms = now_ms;
  if (raw_delta == half_range)
  {
    return ENCODER_AMBIGUOUS_DELTA;
  }
  int64_t delta = (int64_t)raw_delta;
  if (raw_delta > half_range)
  {
    delta -= (int64_t)modulus;
  }
  delta *= encoder->forward_sign;
  measurement->delta_counts = (int32_t)delta;
  measurement->elapsed_ms = elapsed_ms;
  measurement->rpm =
      (float)delta * 60000.0f / ((float)encoder->counts_per_wheel_revolution * (float)elapsed_ms);
  return ENCODER_OK;
}
