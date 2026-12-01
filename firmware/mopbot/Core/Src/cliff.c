#include "cliff.h"
#include "robot_state.h"
#include <stddef.h>
#include <string.h>
void cliff_init(cliff_t *sensor)
{
  if (sensor == NULL)
  {
    return;
  }
  memset(sensor, 0, sizeof(*sensor));
}
void cliff_begin_calibration(cliff_t *sensor, uint32_t now_ms)
{
  if (sensor == NULL)
  {
    return;
  }
  cliff_init(sensor);
  sensor->calibrating = true;
  sensor->calibration_ms = now_ms;
  sensor->minimum[0] = 4095U;
  sensor->minimum[1] = 4095U;
}
void cliff_update(cliff_t *sensor, const uint16_t off[2], const uint16_t on[2], bool valid, uint32_t now_ms)
{
  if (sensor == NULL)
  {
    return;
  }
  if (off == NULL || on == NULL)
  {
    valid = false;
  }
  if (sensor->calibrating && (uint32_t)(now_ms - sensor->calibration_ms) > 2000U)
  {
    sensor->calibrating = false;
  }
  if (sensor->calibrating && sensor->samples != 0U && (uint32_t)(now_ms - sensor->sample_ms) > CLIFF_MAX_AGE_MS)
  {
    sensor->calibrating = false;
  }
  for (unsigned i = 0U; i < 2U; ++i)
  {
    if (off == NULL || on == NULL)
    {
      break;
    }
    sensor->off[i] = off[i];
    sensor->on[i] = on[i];
    sensor->contrast[i] = 0U;
    if (off[i] > 4095U || on[i] > 4095U || off[i] < CLIFF_MIN_CONTRAST || on[i] > off[i])
    {
      valid = false;
    }
    else
    {
      sensor->contrast[i] = off[i] - on[i];
    }
  }
  sensor->valid = valid;
  sensor->sample_ms = now_ms;
  if (!valid)
  {
    sensor->calibrating = false;
    return;
  }
  if (sensor->calibrating)
  {
    for (unsigned i = 0U; i < 2U; ++i)
    {
      if (sensor->contrast[i] < CLIFF_MIN_CONTRAST)
      {
        sensor->calibrating = false;
        return;
      }
      if (sensor->contrast[i] < sensor->minimum[i])
      {
        sensor->minimum[i] = sensor->contrast[i];
      }
      if (sensor->contrast[i] > sensor->maximum[i])
      {
        sensor->maximum[i] = sensor->contrast[i];
      }
      if ((uint32_t)(sensor->maximum[i] - sensor->minimum[i]) * 5U > sensor->minimum[i])
      {
        sensor->calibrating = false;
        return;
      }
      sensor->sum[i] += sensor->contrast[i];
    }
    ++sensor->samples;
    if (sensor->samples >= CLIFF_CALIBRATION_SAMPLES)
    {
      for (unsigned i = 0U; i < 2U; ++i)
      {
        sensor->baseline[i] = sensor->sum[i] / CLIFF_CALIBRATION_SAMPLES;
      }
      sensor->calibrated = true;
      sensor->calibrating = false;
    }
  }
  if (!sensor->calibrated)
  {
    return;
  }
  for (unsigned i = 0U; i < 2U; ++i)
  {
    if ((uint32_t)sensor->contrast[i] * 100U <= (uint32_t)sensor->baseline[i] * 50U)
    {
      sensor->detected[i] = true;
    }
    else if ((uint32_t)sensor->contrast[i] * 100U >= (uint32_t)sensor->baseline[i] * 70U)
    {
      sensor->detected[i] = false;
    }
  }
}
uint32_t cliff_faults(const cliff_t *sensor, uint32_t now_ms)
{
  if (sensor == NULL)
  {
    return ROBOT_FAULT_SENSOR;
  }
  uint32_t faults = 0U;
  if (!sensor->valid || !sensor->calibrated || (uint32_t)(now_ms - sensor->sample_ms) > CLIFF_MAX_AGE_MS)
  {
    faults |= ROBOT_FAULT_SENSOR;
  }
  if (sensor->detected[0] || sensor->detected[1])
  {
    faults |= ROBOT_FAULT_CLIFF;
  }
  return faults;
}
