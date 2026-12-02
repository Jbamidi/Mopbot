#include "board_profile.h"
#include "inertial_sensors.h"
#include "imu_i2c.h"
#include "sensor_i2c.h"
#include "watchdog.h"
#include "motor_output.h"
#include "main.h"
#include "stm32g0xx_it.h"
#include "bmi270_maximum_fifo.h"
static struct bmi2_dev imu;
static uint8_t imu_address = 0x68U;
static inertial_snapshot_t state;
static uint32_t last_poll_ms;
#if !MOPBOT_BOARD_D
static uint32_t mag_started_ms;
static bool mag_pending;
#endif
static int8_t imu_read(uint8_t reg, uint8_t *data, uint32_t length, void *context)
{
  if (context != &imu_address || !imu_i2c_read(imu_address, reg, data, length))
  {
    return -1;
  }
  return 0;
}
static int8_t imu_write(uint8_t reg, const uint8_t *data, uint32_t length, void *context)
{
  if (context != &imu_address || !imu_i2c_write(imu_address, reg, data, length))
  {
    return -1;
  }
  return 0;
}
static void imu_delay(uint32_t microseconds, void *context)
{
  (void)context;
  if (microseconds > 0U)
  {
    sensor_delay_ms(microseconds / 1000U + 1U);
  }
}
static bool configure_imu(void)
{
  imu = (struct bmi2_dev){.intf = BMI2_I2C_INTF,
                          .intf_ptr = &imu_address,
                          .read = imu_read,
                          .write = imu_write,
                          .delay_us = imu_delay,
                          .read_write_len = 32U};
  if (!imu_i2c_read(imu_address, 0U, &state.imu_id, 1U) || state.imu_id != 0x24U)
  {
    state.imu_error = -1;
    return false;
  }
  state.imu_error = bmi270_maximum_fifo_init(&imu);
  if (state.imu_error != BMI2_OK)
  {
    return false;
  }
  state.imu_error = bmi2_set_adv_power_save(0U, &imu);
  if (state.imu_error != BMI2_OK)
  {
    return false;
  }
  struct bmi2_sens_config config[2] = {{.type = BMI2_ACCEL}, {.type = BMI2_GYRO}};
  state.imu_error = bmi2_get_sensor_config(config, 2U, &imu);
  if (state.imu_error != BMI2_OK)
  {
    return false;
  }
  config[0].cfg.acc.odr = BMI2_ACC_ODR_100HZ;
  config[0].cfg.acc.range = BMI2_ACC_RANGE_2G;
  config[0].cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4;
  config[0].cfg.acc.filter_perf = BMI2_PERF_OPT_MODE;
  config[1].cfg.gyr.odr = BMI2_GYR_ODR_100HZ;
  config[1].cfg.gyr.range = BMI2_GYR_RANGE_250;
  config[1].cfg.gyr.bwp = BMI2_GYR_NORMAL_MODE;
  config[1].cfg.gyr.noise_perf = BMI2_PERF_OPT_MODE;
  config[1].cfg.gyr.filter_perf = BMI2_PERF_OPT_MODE;
  state.imu_error = bmi2_set_sensor_config(config, 2U, &imu);
  if (state.imu_error != BMI2_OK)
  {
    return false;
  }
  const uint8_t sensors[2] = {BMI2_ACCEL, BMI2_GYRO};
  state.imu_error = bmi2_sensor_enable(sensors, 2U, &imu);
  return state.imu_error == BMI2_OK;
}
#if !MOPBOT_BOARD_D
static bool mag_write(uint8_t reg, uint8_t value)
{
  return imu_i2c_write(0x30U, reg, &value, 1U);
}
#endif
bool inertial_sensors_init(void)
{
  if (motor_output_is_armed() || !watchdog_begin_maintenance())
  {
    return false;
  }
  state = (inertial_snapshot_t){0};
#if !MOPBOT_BOARD_D
  mag_pending = false;
#endif
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOC);
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_12);
  LL_GPIO_SetPinOutputType(GPIOC, LL_GPIO_PIN_12, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_12, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_12, LL_GPIO_MODE_OUTPUT);
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_6, LL_GPIO_MODE_INPUT);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_6, LL_GPIO_PULL_NO);
#if !MOPBOT_BOARD_D
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_7, LL_GPIO_MODE_INPUT);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_7, LL_GPIO_PULL_NO);
#endif
  sensor_delay_ms(20U);
  LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_12);
  sensor_delay_ms(20U);
  if (!imu_i2c_init())
  {
    watchdog_end_maintenance();
    return false;
  }
  state.imu_online = configure_imu();
#if !MOPBOT_BOARD_D
  state.mag_id_read = imu_i2c_read_detailed(0x30U, 0x2FU, &state.mag_id, 1U);
  state.mag_online = state.mag_id_read.stage == IMU_I2C_READ_OK && state.mag_id == 0x30U &&
                     mag_write(0x0AU, 0U) && mag_write(0x09U, 0x08U);
  sensor_delay_ms(2U);
#endif
  last_poll_ms = uptime_ms();
  watchdog_end_maintenance();
#if MOPBOT_BOARD_D
  return state.imu_online;
#else
  return state.imu_online && state.mag_online;
#endif
}
void inertial_sensors_poll(uint32_t now_ms)
{
  if ((uint32_t)(now_ms - last_poll_ms) < 20U)
  {
    return;
  }
  last_poll_ms = now_ms;
  if (state.imu_online)
  {
    struct bmi2_sens_data data = {0};
    state.imu_error = bmi2_get_sensor_data(&data, &imu);
    if (state.imu_error != BMI2_OK)
    {
      state.imu_valid = false;
      state.imu_online = false;
    }
    else if ((data.status & (BMI2_DRDY_ACC | BMI2_DRDY_GYR)) == (BMI2_DRDY_ACC | BMI2_DRDY_GYR))
    {
      state.acceleration[0] = data.acc.x;
      state.acceleration[1] = data.acc.y;
      state.acceleration[2] = data.acc.z;
      state.gyroscope[0] = data.gyr.x;
      state.gyroscope[1] = data.gyr.y;
      state.gyroscope[2] = data.gyr.z;
      state.imu_ms = uptime_ms();
      state.imu_valid = true;
    }
  }
#if !MOPBOT_BOARD_D
  if (!state.mag_online)
  {
    return;
  }
  if (!mag_pending)
  {
    if (!mag_write(0x09U, 0x21U))
    {
      state.mag_online = false;
      state.mag_valid = false;
      return;
    }
    mag_started_ms = uptime_ms();
    mag_pending = true;
    return;
  }
  uint8_t status;
  if (!imu_i2c_read(0x30U, 0x08U, &status, 1U))
  {
    state.mag_online = false;
    state.mag_valid = false;
    return;
  }
  if ((status & 1U) == 0U)
  {
    if ((uint32_t)(uptime_ms() - mag_started_ms) > 100U)
    {
      state.mag_online = false;
      state.mag_valid = false;
    }
    return;
  }
  uint8_t data[7];
  if (!imu_i2c_read(0x30U, 0U, data, sizeof(data)))
  {
    state.mag_online = false;
    state.mag_valid = false;
    return;
  }
  for (unsigned i = 0U; i < 3U; ++i)
  {
    const uint32_t high = ((uint32_t)data[i * 2U] << 10U) | ((uint32_t)data[i * 2U + 1U] << 2U);
    const uint32_t low = ((uint32_t)data[6] >> (6U - i * 2U)) & 3U;
    state.magnetic[i] = (int32_t)(high | low) - 131072;
  }
  state.mag_ms = uptime_ms();
  state.mag_valid = true;
  mag_pending = false;
#endif
}
inertial_snapshot_t inertial_sensors_snapshot(uint32_t now_ms)
{
  inertial_snapshot_t snapshot = state;
  if ((uint32_t)(now_ms - state.imu_ms) > 200U)
  {
    snapshot.imu_valid = false;
  }
  if ((uint32_t)(now_ms - state.mag_ms) > 200U)
  {
    snapshot.mag_valid = false;
  }
  return snapshot;
}
