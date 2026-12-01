#ifndef MOPBOT_IMU_I2C_H
#define MOPBOT_IMU_I2C_H
#include <stdbool.h>
#include <stdint.h>
typedef enum
{
  IMU_I2C_READ_NOT_RUN,
  IMU_I2C_READ_OK,
  IMU_I2C_READ_START,
  IMU_I2C_READ_ADDRESS,
  IMU_I2C_READ_REGISTER,
  IMU_I2C_READ_DATA,
  IMU_I2C_READ_STOP
} imu_i2c_read_stage_t;
typedef struct
{
  imu_i2c_read_stage_t stage;
  uint32_t isr;
} imu_i2c_read_result_t;
bool imu_i2c_init(void);
imu_i2c_read_result_t imu_i2c_read_detailed(uint8_t address, uint8_t reg, uint8_t *data, uint32_t count);
bool imu_i2c_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t count);
bool imu_i2c_write(uint8_t address, uint8_t reg, const uint8_t *data, uint32_t count);
#endif
