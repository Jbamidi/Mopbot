#include "vl53l0x_platform.h"
#include "sensor_i2c.h"
#include "motor_output.h"

VL53L0X_Error VL53L0X_WriteMulti(VL53L0X_DEV dev, uint8_t index, uint8_t *data, uint32_t count)
{
  if (dev != NULL && sensor_i2c_write(dev->I2cDevAddr >> 1U, index, data, count))
  {
    return VL53L0X_ERROR_NONE;
  }
  motor_output_stop();
  return VL53L0X_ERROR_CONTROL_INTERFACE;
}

VL53L0X_Error VL53L0X_ReadMulti(VL53L0X_DEV dev, uint8_t index, uint8_t *data, uint32_t count)
{
  if (dev != NULL && sensor_i2c_read(dev->I2cDevAddr >> 1U, index, data, count))
  {
    return VL53L0X_ERROR_NONE;
  }
  motor_output_stop();
  return VL53L0X_ERROR_CONTROL_INTERFACE;
}

VL53L0X_Error VL53L0X_WrByte(VL53L0X_DEV dev, uint8_t index, uint8_t value)
{
  return VL53L0X_WriteMulti(dev, index, &value, 1U);
}

VL53L0X_Error VL53L0X_WrWord(VL53L0X_DEV dev, uint8_t index, uint16_t value)
{
  uint8_t data[2] = {(uint8_t)(value >> 8U), (uint8_t)value};
  return VL53L0X_WriteMulti(dev, index, data, 2U);
}

VL53L0X_Error VL53L0X_WrDWord(VL53L0X_DEV dev, uint8_t index, uint32_t value)
{
  uint8_t data[4] = {(uint8_t)(value >> 24U), (uint8_t)(value >> 16U), (uint8_t)(value >> 8U),
                     (uint8_t)value};
  return VL53L0X_WriteMulti(dev, index, data, 4U);
}

VL53L0X_Error VL53L0X_RdByte(VL53L0X_DEV dev, uint8_t index, uint8_t *value)
{
  return VL53L0X_ReadMulti(dev, index, value, 1U);
}

VL53L0X_Error VL53L0X_RdWord(VL53L0X_DEV dev, uint8_t index, uint16_t *value)
{
  if (value == NULL)
  {
    return VL53L0X_ERROR_INVALID_PARAMS;
  }
  uint8_t data[2];
  VL53L0X_Error status = VL53L0X_ReadMulti(dev, index, data, 2U);
  if (status == VL53L0X_ERROR_NONE)
  {
    *value = ((uint16_t)data[0] << 8U) | data[1];
  }
  return status;
}

VL53L0X_Error VL53L0X_RdDWord(VL53L0X_DEV dev, uint8_t index, uint32_t *value)
{
  if (value == NULL)
  {
    return VL53L0X_ERROR_INVALID_PARAMS;
  }
  uint8_t data[4];
  VL53L0X_Error status = VL53L0X_ReadMulti(dev, index, data, 4U);
  if (status == VL53L0X_ERROR_NONE)
  {
    *value = ((uint32_t)data[0] << 24U) | ((uint32_t)data[1] << 16U) | ((uint32_t)data[2] << 8U) | data[3];
  }
  return status;
}

VL53L0X_Error VL53L0X_UpdateByte(VL53L0X_DEV dev, uint8_t index, uint8_t and_mask, uint8_t or_mask)
{
  uint8_t value;
  VL53L0X_Error status = VL53L0X_RdByte(dev, index, &value);
  if (status != VL53L0X_ERROR_NONE)
  {
    return status;
  }
  return VL53L0X_WrByte(dev, index, (value & and_mask) | or_mask);
}

VL53L0X_Error VL53L0X_PollingDelay(VL53L0X_DEV dev)
{
  (void)dev;
  sensor_delay_ms(2U);
  return VL53L0X_ERROR_NONE;
}
