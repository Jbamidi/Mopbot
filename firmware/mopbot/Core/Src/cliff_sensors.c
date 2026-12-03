#include "cliff_sensors.h"
#include "board_adc.h"
#include "main.h"
#include "stm32g0xx_it.h"
#include "motor_output.h"
#include "robot_control.h"
#include <stddef.h>
#include "board_hardware.h"
#include "board_profile.h"
static cliff_t sensor;
static bool initialized;
static uint8_t phase;
static uint32_t phase_ms;
static uint16_t off[2];
static uint16_t on[2];
static void leds_off(void)
{
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_0 | LL_GPIO_PIN_1);
}
static void fail_read(uint32_t now_ms)
{
  leds_off();
  initialized = false;
  cliff_update(&sensor, NULL, NULL, false, now_ms);
  robot_control_trip_fault(ROBOT_FAULT_SENSOR);
}
bool cliff_sensors_init(void)
{
  if (motor_output_is_armed())
  {
    return false;
  }
  initialized = false;
  cliff_init(&sensor);
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOC);
  leds_off();
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_0, LL_GPIO_MODE_OUTPUT);
  LL_GPIO_SetPinOutputType(GPIOC, LL_GPIO_PIN_0, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinSpeed(GPIOC, LL_GPIO_PIN_0, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_0, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_1, LL_GPIO_MODE_OUTPUT);
  LL_GPIO_SetPinOutputType(GPIOC, LL_GPIO_PIN_1, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinSpeed(GPIOC, LL_GPIO_PIN_1, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_1, LL_GPIO_PULL_NO);
  if (!board_adc_init())
  {
    return false;
  }
  phase = 0U;
  phase_ms = uptime_ms();
  initialized = true;
  return true;
}
bool cliff_sensors_calibrate(uint32_t now_ms)
{
  if (motor_output_is_armed())
  {
    return false;
  }
  if (!initialized && !cliff_sensors_init())
  {
    return false;
  }
  cliff_begin_calibration(&sensor, now_ms);
  leds_off();
  phase = 0U;
  phase_ms = uptime_ms();
  return true;
}
void cliff_sensors_poll(uint32_t now_ms)
{
  if (!initialized || (uint32_t)(now_ms - phase_ms) < 5U)
  {
    return;
  }
  if ((uint32_t)(now_ms - phase_ms) > CLIFF_MAX_AGE_MS)
  {
    leds_off();
    cliff_update(&sensor, NULL, NULL, false, now_ms);
    phase = 0U;
    phase_ms = now_ms;
    if (motor_output_is_armed())
    {
      robot_control_trip_fault(ROBOT_FAULT_SENSOR);
    }
    return;
  }
  if (phase == 0U)
  {
    if (!board_adc_read(BOARD_CLIFF_LEFT_CHANNEL, &off[0]) || !board_adc_read(BOARD_CLIFF_RIGHT_CHANNEL, &off[1]))
    {
      fail_read(uptime_ms());
      return;
    }
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_0);
    phase = 1U;
  }
  else if (phase == 1U)
  {
    if (!board_adc_read(BOARD_CLIFF_LEFT_CHANNEL, &on[0]))
    {
      fail_read(uptime_ms());
      return;
    }
    leds_off();
    phase = 2U;
  }
  else if (phase == 2U)
  {
    LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_1);
    phase = 3U;
  }
  else
  {
    if (!board_adc_read(BOARD_CLIFF_RIGHT_CHANNEL, &on[1]))
    {
      fail_read(uptime_ms());
      return;
    }
    leds_off();
    cliff_update(&sensor, off, on, true, uptime_ms());
    if (cliff_faults(&sensor, uptime_ms()) != 0U && motor_output_is_armed())
    {
      robot_control_trip_fault((robot_fault_t)cliff_faults(&sensor, uptime_ms()));
    }
    phase = 0U;
  }
  phase_ms = uptime_ms();
}
uint32_t cliff_sensors_faults(uint32_t now_ms)
{
  if (!BOARD_HAS_CLIFF_SENSORS)
  {
    return 0U;
  }
  return cliff_faults(&sensor, now_ms);
}
cliff_t cliff_sensors_snapshot(void)
{
  return sensor;
}
