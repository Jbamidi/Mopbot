#ifndef MOPBOT_SENSOR_I2C_H
#define MOPBOT_SENSOR_I2C_H
#include <stdbool.h>
#include <stdint.h>
bool sensor_i2c_init(void);
bool sensor_i2c_write(uint8_t address, uint8_t reg, const uint8_t *data, uint32_t count);
bool sensor_i2c_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t count);
void sensor_delay_ms(uint32_t duration_ms);
#endif
