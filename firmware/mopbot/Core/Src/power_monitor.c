#include "board_profile.h"
#include "power_monitor.h"
#include "robot_state.h"
#include <stddef.h>
void power_monitor_init(power_monitor_t *monitor)
{
  if (monitor == NULL)
  {
    return;
  }
  *monitor = (power_monitor_t){.limits = {.minimum_mv = 10500U,
                                          .maximum_mv = 12900U,
                                          .left_limit_ma = 400U,
                                          .right_limit_ma = 400U,
                                          .pump_limit_ma = 1500U,
                                          .reference_mv = 3300U}};
}
bool power_monitor_configure(power_monitor_t *monitor, const power_limits_t *limits)
{
  if (monitor == NULL || limits == NULL || limits->minimum_mv < 4500U || limits->maximum_mv > 24000U || limits->maximum_mv <= limits->minimum_mv || limits->left_limit_ma == 0U || limits->left_limit_ma > 3000U || limits->right_limit_ma == 0U || limits->right_limit_ma > 3000U || (!MOPBOT_BOARD_D && (limits->pump_limit_ma == 0U || limits->pump_limit_ma > 3000U)) || limits->reference_mv < 2800U || limits->reference_mv > 3600U)
  {
    return false;
  }
  monitor->limits = *limits;
  monitor->valid = false;
  return true;
}
void power_monitor_update(power_monitor_t *monitor, const uint16_t raw[4], bool valid, uint32_t now_ms)
{
  if (monitor == NULL)
  {
    return;
  }
  monitor->valid = false;
  monitor->sample_ms = now_ms;
  if (!valid || raw == NULL)
  {
    return;
  }
  for (unsigned i = 0U; i < (MOPBOT_BOARD_D ? 3U : 4U); ++i)
  {
    monitor->raw[i] = raw[i];
    if (raw[i] >= 4090U)
    {
      return;
    }
  }
  monitor->battery_mv = (uint32_t)(((uint64_t)raw[0] * monitor->limits.reference_mv * 11U + 2047U) / 4095U);
#if MOPBOT_BOARD_D
  for (unsigned i = 0U; i < 2U; ++i)
  {
    monitor->current_ma[i] = (uint32_t)(((uint64_t)raw[i + 1U] * monitor->limits.reference_mv * 2U) / (4095U * 3U));
  }
#else
  for (unsigned i = 0U; i < 3U; ++i)
  {
    uint32_t resistance = 10000U;
    if (i == 2U)
    {
      resistance = 2200U;
    }
    monitor->current_ma[i] =
        (uint32_t)(((uint64_t)raw[i + 1U] * monitor->limits.reference_mv * 1500U) / (4095U * resistance));
  }
#endif
  monitor->valid = true;
}
uint32_t power_monitor_faults(const power_monitor_t *monitor, uint32_t now_ms)
{
  if (monitor == NULL || !monitor->valid || (uint32_t)(now_ms - monitor->sample_ms) > 150U)
  {
    return ROBOT_FAULT_POWER;
  }
  if (monitor->battery_mv < monitor->limits.minimum_mv || monitor->battery_mv > monitor->limits.maximum_mv || monitor->current_ma[0] > monitor->limits.left_limit_ma || monitor->current_ma[1] > monitor->limits.right_limit_ma || (!MOPBOT_BOARD_D && monitor->current_ma[2] > monitor->limits.pump_limit_ma))
  {
    return ROBOT_FAULT_POWER;
  }
  return 0U;
}
