#include "imu_i2c.h"
#include "watchdog.h"
#include "stm32g0xx.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"
#include "stm32g0xx_ll_rcc.h"
#include "stm32g0xx_it.h"
#include <stddef.h>

static uint32_t failed_wait_status;

bool imu_i2c_init(void)
{
  if (SystemCoreClock != 16000000U || LL_RCC_GetAPB1Prescaler() != LL_RCC_APB1_DIV_1)
  {
    return false;
  }
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C1);
  LL_APB1_GRP1_ForceReset(LL_APB1_GRP1_PERIPH_I2C1);
  LL_APB1_GRP1_ReleaseReset(LL_APB1_GRP1_PERIPH_I2C1);
  LL_GPIO_SetPinOutputType(GPIOB, LL_GPIO_PIN_8 | LL_GPIO_PIN_9, LL_GPIO_OUTPUT_OPENDRAIN);
  LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_8, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_9, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_8, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_9, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_8, LL_GPIO_AF_6);
  LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_9, LL_GPIO_AF_6);
  LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_8, LL_GPIO_MODE_ALTERNATE);
  LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);
  I2C1->CR1 = 0U;
  I2C1->TIMINGR = 0x10423D4FU;
  I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  I2C1->CR1 = I2C_CR1_PE;
  return true;
}

static bool wait_flag(uint32_t flag, uint32_t start_ms)
{
  for (;;)
  {
    const uint32_t status = I2C1->ISR;
    if ((status & (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO | I2C_ISR_OVR)) != 0U || (uint32_t)(uptime_ms() - start_ms) >= 10U)
    {
      failed_wait_status = status;
      return false;
    }
    if ((status & flag) != 0U)
    {
      return true;
    }
  }
}

static bool abort_transfer(void)
{
  I2C1->CR1 &= ~I2C_CR1_PE;
  I2C1->CR2 = 0U;
  I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  I2C1->CR1 |= I2C_CR1_PE;
  return false;
}

static bool begin_transfer(uint8_t address)
{
  watchdog_service_maintenance();
  if (address < 0x08U || address > 0x77U || (I2C1->CR1 & I2C_CR1_PE) == 0U || (I2C1->ISR & I2C_ISR_BUSY) != 0U)
  {
    return false;
  }
  I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  return true;
}

bool imu_i2c_write(uint8_t address, uint8_t reg, const uint8_t *data, uint32_t count)
{
  if (data == NULL || count == 0U || count > 254U || !begin_transfer(address))
  {
    return false;
  }
  const uint32_t start = uptime_ms();
  I2C1->CR2 =
      ((uint32_t)address << 1U) | ((count + 1U) << I2C_CR2_NBYTES_Pos) | I2C_CR2_AUTOEND | I2C_CR2_START;
  if (!wait_flag(I2C_ISR_TXIS, start))
  {
    return abort_transfer();
  }
  I2C1->TXDR = reg;
  for (uint32_t i = 0U; i < count; i++)
  {
    if (!wait_flag(I2C_ISR_TXIS, start))
    {
      return abort_transfer();
    }
    I2C1->TXDR = data[i];
  }
  if (!wait_flag(I2C_ISR_STOPF, start))
  {
    return abort_transfer();
  }
  I2C1->ICR = I2C_ICR_STOPCF;
  return true;
}

static imu_i2c_read_result_t read_failure(imu_i2c_read_stage_t stage)
{
  const imu_i2c_read_result_t result = {stage, failed_wait_status};
  (void)abort_transfer();
  return result;
}

imu_i2c_read_result_t imu_i2c_read_detailed(uint8_t address, uint8_t reg, uint8_t *data, uint32_t count)
{
  if (data == NULL || count == 0U || count > 255U)
  {
    return (imu_i2c_read_result_t){IMU_I2C_READ_NOT_RUN, 0U};
  }
  if (!begin_transfer(address))
  {
    return (imu_i2c_read_result_t){IMU_I2C_READ_START, I2C1->ISR};
  }
  const uint32_t start = uptime_ms();
  I2C1->CR2 = ((uint32_t)address << 1U) | (1U << I2C_CR2_NBYTES_Pos) | I2C_CR2_START;
  if (!wait_flag(I2C_ISR_TXIS, start))
  {
    return read_failure(IMU_I2C_READ_ADDRESS);
  }
  I2C1->TXDR = reg;
  if (!wait_flag(I2C_ISR_TC, start))
  {
    return read_failure(IMU_I2C_READ_REGISTER);
  }
  I2C1->CR2 = ((uint32_t)address << 1U) | (count << I2C_CR2_NBYTES_Pos) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND |
              I2C_CR2_START;
  for (uint32_t i = 0U; i < count; i++)
  {
    if (!wait_flag(I2C_ISR_RXNE, start))
    {
      return read_failure(IMU_I2C_READ_DATA);
    }
    data[i] = (uint8_t)I2C1->RXDR;
  }
  if (!wait_flag(I2C_ISR_STOPF, start))
  {
    return read_failure(IMU_I2C_READ_STOP);
  }
  I2C1->ICR = I2C_ICR_STOPCF;
  return (imu_i2c_read_result_t){IMU_I2C_READ_OK, 0U};
}

bool imu_i2c_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t count)
{
  return imu_i2c_read_detailed(address, reg, data, count).stage == IMU_I2C_READ_OK;
}
