#include "sensor_i2c.h"
#include "watchdog.h"
#include "stm32g0xx.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"
#include "stm32g0xx_ll_rcc.h"
#include "stm32g0xx_it.h"
#include <stddef.h>

void sensor_delay_ms(uint32_t duration_ms)
{
  watchdog_service_maintenance();
  const uint32_t start = uptime_ms();
  while ((uint32_t)(uptime_ms() - start) < duration_ms)
  {
  }
}

bool sensor_i2c_init(void)
{
  if (SystemCoreClock != 16000000U || LL_RCC_GetAPB1Prescaler() != LL_RCC_APB1_DIV_1)
  {
    return false;
  }
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_I2C2);
  LL_APB1_GRP1_ForceReset(LL_APB1_GRP1_PERIPH_I2C2);
  LL_APB1_GRP1_ReleaseReset(LL_APB1_GRP1_PERIPH_I2C2);
  LL_GPIO_SetPinOutputType(GPIOB, LL_GPIO_PIN_10 | LL_GPIO_PIN_11, LL_GPIO_OUTPUT_OPENDRAIN);
  LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_10, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_11, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_10, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_11, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_10, LL_GPIO_AF_6);
  LL_GPIO_SetAFPin_8_15(GPIOB, LL_GPIO_PIN_11, LL_GPIO_AF_6);
  LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE);
  LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_11, LL_GPIO_MODE_ALTERNATE);
  I2C2->CR1 = 0U;
  I2C2->TIMINGR = 0x10423D4FU;
  I2C2->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  I2C2->CR1 = I2C_CR1_PE;
  return true;
}

static bool wait_flag(uint32_t flag, uint32_t start_ms)
{
  for (;;)
  {
    const uint32_t status = I2C2->ISR;
    if ((status & (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO | I2C_ISR_OVR)) != 0U)
    {
      return false;
    }
    if ((uint32_t)(uptime_ms() - start_ms) >= 10U)
    {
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
  I2C2->CR1 &= ~I2C_CR1_PE;
  I2C2->CR2 = 0U;
  I2C2->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  I2C2->CR1 |= I2C_CR1_PE;
  return false;
}

static bool begin_transfer(uint8_t address)
{
  watchdog_service_maintenance();
  if (address < 0x08U || address > 0x77U || (I2C2->CR1 & I2C_CR1_PE) == 0U || (I2C2->ISR & I2C_ISR_BUSY) != 0U)
  {
    return false;
  }
  I2C2->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF | I2C_ICR_ARLOCF | I2C_ICR_OVRCF;
  return true;
}

bool sensor_i2c_write(uint8_t address, uint8_t reg, const uint8_t *data, uint32_t count)
{
  if (data == NULL || count == 0U || count > 254U || !begin_transfer(address))
  {
    return false;
  }
  const uint32_t start = uptime_ms();
  I2C2->CR2 =
      ((uint32_t)address << 1U) | ((count + 1U) << I2C_CR2_NBYTES_Pos) | I2C_CR2_AUTOEND | I2C_CR2_START;
  if (!wait_flag(I2C_ISR_TXIS, start))
  {
    return abort_transfer();
  }
  I2C2->TXDR = reg;
  for (uint32_t i = 0U; i < count; i++)
  {
    if (!wait_flag(I2C_ISR_TXIS, start))
    {
      return abort_transfer();
    }
    I2C2->TXDR = data[i];
  }
  if (!wait_flag(I2C_ISR_STOPF, start))
  {
    return abort_transfer();
  }
  I2C2->ICR = I2C_ICR_STOPCF;
  return true;
}

bool sensor_i2c_read(uint8_t address, uint8_t reg, uint8_t *data, uint32_t count)
{
  if (data == NULL || count == 0U || count > 255U || !begin_transfer(address))
  {
    return false;
  }
  const uint32_t start = uptime_ms();
  I2C2->CR2 = ((uint32_t)address << 1U) | (1U << I2C_CR2_NBYTES_Pos) | I2C_CR2_START;
  if (!wait_flag(I2C_ISR_TXIS, start))
  {
    return abort_transfer();
  }
  I2C2->TXDR = reg;
  if (!wait_flag(I2C_ISR_TC, start))
  {
    return abort_transfer();
  }
  I2C2->CR2 = ((uint32_t)address << 1U) | (count << I2C_CR2_NBYTES_Pos) | I2C_CR2_RD_WRN | I2C_CR2_AUTOEND |
              I2C_CR2_START;
  for (uint32_t i = 0U; i < count; i++)
  {
    if (!wait_flag(I2C_ISR_RXNE, start))
    {
      return abort_transfer();
    }
    data[i] = (uint8_t)I2C2->RXDR;
  }
  if (!wait_flag(I2C_ISR_STOPF, start))
  {
    return abort_transfer();
  }
  I2C2->ICR = I2C_ICR_STOPCF;
  return true;
}
