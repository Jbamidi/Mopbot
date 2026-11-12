#ifndef MOPBOT_INERTIAL_SENSORS_H
#define MOPBOT_INERTIAL_SENSORS_H
#include <stdbool.h>
#include <stdint.h>
#include "imu_i2c.h"
typedef struct
{
  int16_t acceleration[3];
  int16_t gyroscope[3];
  int32_t magnetic[3];
  uint32_t imu_ms;
  uint32_t mag_ms;
  uint8_t imu_id;
  uint8_t mag_id;
  imu_i2c_read_result_t mag_id_read;
  int8_t imu_error;
  bool imu_online;
  bool mag_online;
  bool imu_valid;
  bool mag_valid;
} inertial_snapshot_t;
bool inertial_sensors_init(void);
void inertial_sensors_poll(uint32_t now_ms);
inertial_snapshot_t inertial_sensors_snapshot(uint32_t now_ms);
#endif
