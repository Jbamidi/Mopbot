#include "board_adc.h"
#include "main.h"
#include "stm32g0xx_it.h"
#include "sensor_i2c.h"
#include "motor_output.h"
#include <stddef.h>
#include "board_hardware.h"
static bool ready;
static bool wait_bits(volatile uint32_t *reg, uint32_t mask, bool set)
{
  const uint32_t start = uptime_ms();
  while (((*reg & mask) != 0U) != set)
  {
    if ((uint32_t)(uptime_ms() - start) >= 2U)
    {
      ready = false;
      motor_output_stop();
      return false;
    }
  }
  return true;
}
bool board_adc_init(void)
{
  if (ready)
  {
    return true;
  }
  if (motor_output_is_armed())
  {
    return false;
  }
  ready = false;
#if defined(MOPBOT_NUCLEO_HARDWARE)
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOB);
#else
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
#endif
  LL_GPIO_SetPinMode(BOARD_CLIFF_LEFT_PORT, BOARD_CLIFF_LEFT_PIN, LL_GPIO_MODE_ANALOG);
  LL_GPIO_SetPinPull(BOARD_CLIFF_LEFT_PORT, BOARD_CLIFF_LEFT_PIN, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(BOARD_CLIFF_RIGHT_PORT, BOARD_CLIFF_RIGHT_PIN, LL_GPIO_MODE_ANALOG);
  LL_GPIO_SetPinPull(BOARD_CLIFF_RIGHT_PORT, BOARD_CLIFF_RIGHT_PIN, LL_GPIO_PULL_NO);
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB | LL_IOP_GRP1_PERIPH_GPIOC);
  LL_GPIO_SetPinMode(BOARD_LEFT_CURRENT_PORT, BOARD_LEFT_CURRENT_PIN, LL_GPIO_MODE_ANALOG);
  LL_GPIO_SetPinPull(BOARD_LEFT_CURRENT_PORT, BOARD_LEFT_CURRENT_PIN, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_12, LL_GPIO_MODE_ANALOG);
  LL_GPIO_SetPinPull(GPIOB, LL_GPIO_PIN_12, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_4, LL_GPIO_MODE_ANALOG);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_4, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_5, LL_GPIO_MODE_ANALOG);
  LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_5, LL_GPIO_PULL_NO);
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_ADC);
  LL_APB2_GRP1_ForceReset(LL_APB2_GRP1_PERIPH_ADC);
  LL_APB2_GRP1_ReleaseReset(LL_APB2_GRP1_PERIPH_ADC);
  ADC1->CFGR1 = 0U;
  ADC1->CFGR2 = ADC_CFGR2_CKMODE_0;
  ADC1->SMPR = ADC_SMPR_SMP1;
  ADC1->CR = ADC_CR_ADVREGEN;
  sensor_delay_ms(1U);
  ADC1->CR |= ADC_CR_ADCAL;
  if (!wait_bits(&ADC1->CR, ADC_CR_ADCAL, false))
  {
    return false;
  }
  sensor_delay_ms(1U);
  ADC1->ISR = ADC_ISR_ADRDY;
  ADC1->CR |= ADC_CR_ADEN;
  if (!wait_bits(&ADC1->ISR, ADC_ISR_ADRDY, true))
  {
    return false;
  }
  ready = true;
  return true;
}
bool board_adc_read(uint32_t channel, uint16_t *value)
{
  if (!ready || value == NULL || (channel != BOARD_CLIFF_LEFT_CHANNEL && channel != BOARD_CLIFF_RIGHT_CHANNEL && channel != BOARD_LEFT_CURRENT_CHANNEL && channel != BOARD_VIN_CHANNEL && channel != BOARD_RIGHT_CURRENT_CHANNEL && channel != BOARD_PUMP_CURRENT_CHANNEL))
  {
    return false;
  }
  if ((ADC1->CR & ADC_CR_ADEN) == 0U || (ADC1->CR & ADC_CR_ADSTART) != 0U)
  {
    ready = false;
    motor_output_stop();
    return false;
  }
  ADC1->ISR = ADC_ISR_CCRDY;
  ADC1->CHSELR = 1UL << channel;
  if (!wait_bits(&ADC1->ISR, ADC_ISR_CCRDY, true))
  {
    return false;
  }
  ADC1->ISR = ADC_ISR_EOC | ADC_ISR_EOS | ADC_ISR_OVR;
  ADC1->CR |= ADC_CR_ADSTART;
  if (!wait_bits(&ADC1->ISR, ADC_ISR_EOC, true) || !wait_bits(&ADC1->CR, ADC_CR_ADSTART, false))
  {
    return false;
  }
  if ((ADC1->ISR & ADC_ISR_OVR) != 0U)
  {
    ready = false;
    motor_output_stop();
    return false;
  }
  *value = (uint16_t)ADC1->DR;
  return true;
}
