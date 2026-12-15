#include "board_profile.h"
#include "power_sensors.h"
#include "board_adc.h"
#include "motor_output.h"
#include "robot_control.h"
#include "stm32g0xx_it.h"
#include "board_hardware.h"
static power_monitor_t state;
static uint32_t last_poll_ms;
static bool initialized;
bool power_sensors_init(void)
{
  if (motor_output_is_armed())
  {
    return false;
  }
  power_monitor_init(&state);
  initialized = board_adc_init();
  last_poll_ms = uptime_ms() - 50U;
  return initialized;
}
void power_sensors_poll(uint32_t now_ms)
{
  if (!initialized || (uint32_t)(now_ms - last_poll_ms) < 50U)
  {
    return;
  }
  last_poll_ms = now_ms;
  const bool was_armed = motor_output_is_armed();
  uint16_t raw[POWER_ADC_COUNT] = {0};
  bool valid = board_adc_read(BOARD_VIN_CHANNEL, &raw[POWER_ADC_VIN]) && board_adc_read(BOARD_LEFT_CURRENT_CHANNEL, &raw[POWER_ADC_LEFT]) && board_adc_read(BOARD_RIGHT_CURRENT_CHANNEL, &raw[POWER_ADC_RIGHT]);
#if !MOPBOT_BOARD_D
  valid = valid && board_adc_read(BOARD_PUMP_CURRENT_CHANNEL, &raw[POWER_ADC_PUMP]);
#endif
  power_monitor_update(&state, raw, valid, uptime_ms());
  if (!valid)
  {
    initialized = false;
  }
  if (was_armed && power_monitor_faults(&state, uptime_ms()) != 0U)
  {
    robot_control_trip_fault(ROBOT_FAULT_POWER);
  }
}
bool power_sensors_configure(const power_limits_t *limits)
{
  if (motor_output_is_armed() || !power_monitor_configure(&state, limits))
  {
    return false;
  }
  if (!initialized)
  {
    initialized = board_adc_init();
  }
  last_poll_ms = uptime_ms() - 50U;
  return initialized;
}
uint32_t power_sensors_faults(uint32_t now_ms)
{
  return power_monitor_faults(&state, now_ms);
}
power_monitor_t power_sensors_snapshot(void)
{
  return state;
}
