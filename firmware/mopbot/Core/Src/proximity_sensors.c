#include "proximity_sensors.h"
#include "sensor_i2c.h"
#include "watchdog.h"
#include "vl53l0x_api.h"
#include "motor_output.h"
#include "robot_control.h"
#include "robot_state.h"
#include "stm32g0xx_it.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"

static proximity_t state;
static VL53L0X_Dev_t devices[TOF_COUNT];
static bool online[TOF_COUNT];
static bool initialized;
#if MOPBOT_BOARD_D
static uint32_t last_recovery_ms;
#else
static bool measurement_active;
static uint32_t measurement_started_ms;
#endif
static uint32_t current_sensor;
static uint32_t last_poll_ms;
static const uint32_t shutdown_pins[TOF_COUNT] = {
    [TOF_LEFT] = LL_GPIO_PIN_9,
    [TOF_CENTER] = LL_GPIO_PIN_10,
    [TOF_RIGHT] = LL_GPIO_PIN_11,
};

static void read_bumpers(uint32_t now_ms)
{
  proximity_update_bumpers(&state, LL_GPIO_IsInputPinSet(GPIOC, LL_GPIO_PIN_2) == 0U,
                           LL_GPIO_IsInputPinSet(GPIOC, LL_GPIO_PIN_3) == 0U, now_ms);
}

static bool configure_sensor(uint32_t index)
{
  VL53L0X_DEV device = &devices[index];
  *device = (VL53L0X_Dev_t){.I2cDevAddr = 0x52U};
#if MOPBOT_BOARD_D
  uint8_t id[3];
  if (VL53L0X_ReadMulti(device, 0xC0U, id, sizeof(id)) != VL53L0X_ERROR_NONE || id[0] != 0xEEU || id[1] != 0xAAU || id[2] != 0x10U)
  {
    return false;
  }
  const uint8_t address = (uint8_t)((0x2AU + index) << 1U);
  const VL53L0X_DeviceModes mode = VL53L0X_DEVICEMODE_CONTINUOUS_RANGING;
#else
  uint8_t model_id;
  if (VL53L0X_RdByte(device, 0xC0U, &model_id) != VL53L0X_ERROR_NONE || model_id != 0xEEU)
  {
    return false;
  }
  const uint8_t address = (uint8_t)((0x30U + index) << 1U);
  const VL53L0X_DeviceModes mode = VL53L0X_DEVICEMODE_SINGLE_RANGING;
#endif
  if (VL53L0X_DataInit(device) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  if (VL53L0X_SetDeviceAddress(device, address) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  device->I2cDevAddr = address;
  if (VL53L0X_StaticInit(device) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  uint32_t spad_count;
  uint8_t aperture, vhv, phase;
  if (VL53L0X_PerformRefSpadManagement(device, &spad_count, &aperture) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  if (VL53L0X_PerformRefCalibration(device, &vhv, &phase) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  if (VL53L0X_SetDeviceMode(device, mode) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  if (VL53L0X_SetMeasurementTimingBudgetMicroSeconds(device, 33000U) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
  if (VL53L0X_SetGpioConfig(device, 0U, mode, VL53L0X_GPIOFUNCTIONALITY_NEW_MEASURE_READY, VL53L0X_INTERRUPTPOLARITY_LOW) != VL53L0X_ERROR_NONE)
  {
    return false;
  }
#if MOPBOT_BOARD_D
  return VL53L0X_StartMeasurement(device) == VL53L0X_ERROR_NONE;
#else
  return true;
#endif
}

bool proximity_sensors_retry(void)
{
  if (!initialized || motor_output_is_armed() || !watchdog_begin_maintenance())
  {
    return false;
  }
#if !MOPBOT_BOARD_D
  measurement_active = false;
#endif
  current_sensor = TOF_LEFT;
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_9 | LL_GPIO_PIN_10 | LL_GPIO_PIN_11);
  sensor_delay_ms(2U);
  for (uint32_t i = 0U; i < TOF_COUNT; i++)
  {
    online[i] = false;
    proximity_update_range(&state, i, 0U, 255U, false, uptime_ms());
  }
  if (!sensor_i2c_init())
  {
    watchdog_end_maintenance();
    return false;
  }
  bool all_online = true;
  for (uint32_t i = 0U; i < TOF_COUNT; i++)
  {
    LL_GPIO_SetOutputPin(GPIOC, shutdown_pins[i]);
    sensor_delay_ms(5U);
    online[i] = configure_sensor(i);
    if (!online[i])
    {
      LL_GPIO_ResetOutputPin(GPIOC, shutdown_pins[i]);
      all_online = false;
    }
    read_bumpers(uptime_ms());
  }
  last_poll_ms = uptime_ms() - 10U;
#if MOPBOT_BOARD_D
  last_recovery_ms = uptime_ms();
  for (uint32_t i = 0U; i < TOF_COUNT; i++)
  {
    state.ranges[i].sample_ms = last_recovery_ms;
  }
#endif
  watchdog_end_maintenance();
  return all_online;
}

bool proximity_sensors_init(void)
{
  if (motor_output_is_armed())
  {
    return false;
  }
  proximity_init(&state);
  initialized = false;
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOC);
  for (uint32_t pin = LL_GPIO_PIN_2; pin <= LL_GPIO_PIN_3; pin <<= 1U)
  {
#if MOPBOT_BOARD_D
    LL_GPIO_SetPinPull(GPIOC, pin, LL_GPIO_PULL_NO);
#else
    LL_GPIO_SetPinPull(GPIOC, pin, LL_GPIO_PULL_UP);
#endif
    LL_GPIO_SetPinMode(GPIOC, pin, LL_GPIO_MODE_INPUT);
  }
  for (uint32_t i = 0U; i < TOF_COUNT; i++)
  {
    LL_GPIO_ResetOutputPin(GPIOC, shutdown_pins[i]);
    LL_GPIO_SetPinOutputType(GPIOC, shutdown_pins[i], LL_GPIO_OUTPUT_OPENDRAIN);
    LL_GPIO_SetPinPull(GPIOC, shutdown_pins[i], LL_GPIO_PULL_NO);
    LL_GPIO_SetPinMode(GPIOC, shutdown_pins[i], LL_GPIO_MODE_OUTPUT);
  }
  read_bumpers(uptime_ms());
  initialized = true;
  return proximity_sensors_retry();
}

static void advance_sensor(void)
{
  current_sensor = (current_sensor + 1U) % TOF_COUNT;
#if !MOPBOT_BOARD_D
  measurement_active = false;
#endif
}

static void fail_sensor(uint32_t index, uint32_t now_ms)
{
  online[index] = false;
  LL_GPIO_ResetOutputPin(GPIOC, shutdown_pins[index]);
  proximity_update_range(&state, index, 0U, 255U, false, now_ms);
  advance_sensor();
}

void proximity_sensors_poll(uint32_t now_ms)
{
  if (!initialized)
  {
    return;
  }
  read_bumpers(now_ms);
  if ((state.bumper_pressed[0] || state.bumper_pressed[1]) && !robot_control_demo_reversing())
  {
    motor_output_stop();
  }
  if ((uint32_t)(now_ms - last_poll_ms) < 10U)
  {
    return;
  }
  last_poll_ms = now_ms;
#if MOPBOT_BOARD_D
  if ((!online[TOF_LEFT] || !online[TOF_CENTER] || !online[TOF_RIGHT]) && !motor_output_is_armed() && (uint32_t)(now_ms - last_recovery_ms) >= 2000U)
  {
    last_recovery_ms = now_ms;
    (void)proximity_sensors_retry();
    return;
  }
#endif
  const uint32_t index = current_sensor;
  VL53L0X_DEV device = &devices[index];
  if (!online[index])
  {
    advance_sensor();
    return;
  }
#if !MOPBOT_BOARD_D
  if (!measurement_active)
  {
    if (VL53L0X_StartMeasurement(device) != VL53L0X_ERROR_NONE)
    {
      fail_sensor(index, now_ms);
      return;
    }
    measurement_started_ms = now_ms;
    measurement_active = true;
    return;
  }
#endif
  uint8_t ready;
  if (VL53L0X_GetMeasurementDataReady(device, &ready) != VL53L0X_ERROR_NONE)
  {
    fail_sensor(index, now_ms);
    return;
  }
  if (ready == 0U)
  {
#if MOPBOT_BOARD_D
    if ((uint32_t)(now_ms - state.ranges[index].sample_ms) > PROXIMITY_MAX_AGE_MS)
    {
      fail_sensor(index, now_ms);
      return;
    }
    advance_sensor();
#else
    if ((uint32_t)(now_ms - measurement_started_ms) > 100U)
    {
      fail_sensor(index, now_ms);
    }
#endif
    return;
  }
#if MOPBOT_BOARD_D
  uint8_t raw_result[12];
  if (VL53L0X_ReadMulti(device, 0x14U, raw_result, sizeof(raw_result)) != VL53L0X_ERROR_NONE)
  {
    fail_sensor(index, now_ms);
    return;
  }
#endif
  VL53L0X_RangingMeasurementData_t data;
  if (VL53L0X_GetRangingMeasurementData(device, &data) != VL53L0X_ERROR_NONE || VL53L0X_ClearInterruptMask(device, 0U) != VL53L0X_ERROR_NONE)
  {
    fail_sensor(index, now_ms);
    return;
  }
#if MOPBOT_BOARD_D
  const uint16_t raw_mm = ((uint16_t)raw_result[10] << 8U) | raw_result[11];
  const uint8_t raw_status = (raw_result[0] >> 3U) & 0x0FU;
  proximity_update_vl53(&state, index, raw_mm, raw_status, data.RangeMilliMeter, data.RangeStatus, data.SignalRateRtnMegaCps, uptime_ms());
#else
  proximity_update_range(&state, index, data.RangeMilliMeter, data.RangeStatus, true, now_ms);
#endif
  advance_sensor();
}

uint32_t proximity_sensors_faults(uint32_t now_ms)
{
  if (!initialized)
  {
    return ROBOT_FAULT_SENSOR;
  }
  read_bumpers(now_ms);
  return proximity_faults(&state, now_ms);
}

proximity_t proximity_sensors_snapshot(void)
{
  return state;
}
