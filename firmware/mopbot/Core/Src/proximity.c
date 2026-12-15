#include "proximity.h"
#include "robot_state.h"
#include <stddef.h>

#define VL53_MIN_SIGNAL_RATE_MCPS_Q16 16384U

void proximity_init(proximity_t *state)
{
  if (state == NULL)
  {
    return;
  }
  *state = (proximity_t){0};
}

static void update_bumper(proximity_t *state, uint32_t index, bool pressed, uint32_t now_ms)
{
  if (pressed)
  {
    state->bumper_pressed[index] = true;
    state->bumper_releasing[index] = false;
    return;
  }
  if (!state->bumper_pressed[index])
  {
    return;
  }
  if (!state->bumper_releasing[index])
  {
    state->bumper_releasing[index] = true;
    state->release_since_ms[index] = now_ms;
  }
  if ((uint32_t)(now_ms - state->release_since_ms[index]) >= BUMPER_RELEASE_MS)
  {
    state->bumper_pressed[index] = false;
    state->bumper_releasing[index] = false;
  }
}

void proximity_update_bumpers(proximity_t *state, bool left_pressed, bool right_pressed, uint32_t now_ms)
{
  if (state == NULL)
  {
    return;
  }
  update_bumper(state, 0U, left_pressed, now_ms);
  update_bumper(state, 1U, right_pressed, now_ms);
}

void proximity_update_range(proximity_t *state, uint32_t sensor, uint16_t distance_mm, uint8_t range_status, bool valid, uint32_t now_ms)
{
  if (state == NULL || sensor >= TOF_COUNT)
  {
    return;
  }
  proximity_range_t *range = &state->ranges[sensor];
  range->distance_mm = distance_mm;
  range->range_status = range_status;
  range->sample_ms = now_ms;
  range->no_target = false;
  range->valid = valid && range_status == 0U && distance_mm > 0U;
  if (!range->valid)
  {
    return;
  }
  if (distance_mm <= PROXIMITY_STOP_MM)
  {
    range->blocked = true;
  }
  else if (distance_mm >= PROXIMITY_CLEAR_MM)
  {
    range->blocked = false;
  }
}

void proximity_update_vl53(proximity_t *state, uint32_t sensor, uint16_t raw_mm, uint8_t raw_status, uint16_t distance_mm, uint8_t range_status, uint32_t signal_rate, uint32_t now_ms)
{
  if (state == NULL || sensor >= TOF_COUNT)
  {
    return;
  }
  const bool far_sentinel = (raw_status == 4U || raw_status == 6U || raw_status == 9U) && (raw_mm == 8190U || raw_mm == 8191U);
  const bool empty_echo = raw_status == 11U && raw_mm == 0U;
  proximity_update_range(state, sensor, distance_mm, range_status, true, now_ms);
  proximity_range_t *range = &state->ranges[sensor];
  if (far_sentinel || empty_echo)
  {
    range->valid = true;
    range->blocked = false;
    range->no_target = true;
  }
  else if (!range->valid || signal_rate < VL53_MIN_SIGNAL_RATE_MCPS_Q16)
  {
    range->valid = true;
    range->blocked = true;
  }
}

uint32_t proximity_faults(const proximity_t *state, uint32_t now_ms)
{
  if (state == NULL)
  {
    return ROBOT_FAULT_SENSOR;
  }
  uint32_t faults = 0U;
  if (state->bumper_pressed[0] || state->bumper_pressed[1])
  {
    faults |= ROBOT_FAULT_BUMPER;
  }
  for (uint32_t i = 0U; i < TOF_COUNT; i++)
  {
    const proximity_range_t *range = &state->ranges[i];
    if (!range->valid || (uint32_t)(now_ms - range->sample_ms) > PROXIMITY_MAX_AGE_MS)
    {
      faults |= ROBOT_FAULT_SENSOR;
    }
    if (range->blocked)
    {
      faults |= ROBOT_FAULT_OBSTACLE;
    }
  }
  return faults;
}
