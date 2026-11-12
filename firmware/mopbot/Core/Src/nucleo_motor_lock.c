#include "motor_output.h"
#include "main.h"
#if !defined(MOPBOT_NUCLEO_G071RB)
#error Nucleo_motor_lock_requires_Nucleo_build
#endif
static void hold_low(GPIO_TypeDef *port, uint32_t pin)
{
  LL_GPIO_ResetOutputPin(port, pin);
  LL_GPIO_SetPinPull(port, pin, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinOutputType(port, pin, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_OUTPUT);
}
bool motor_output_init(void)
{
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOC | LL_IOP_GRP1_PERIPH_GPIOD);
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM1);
  motor_output_stop();
  hold_low(GPIOC, LL_GPIO_PIN_8);
  hold_low(GPIOA, LL_GPIO_PIN_8);
  hold_low(GPIOA, LL_GPIO_PIN_9);
  hold_low(GPIOA, LL_GPIO_PIN_10);
  hold_low(GPIOD, LL_GPIO_PIN_0);
  hold_low(GPIOD, LL_GPIO_PIN_1);
  return true;
}
void motor_output_stop(void)
{
  TIM1->BDTR = 0U;
  TIM1->CR1 = 0U;
  TIM1->CCER = 0U;
  TIM1->CCR1 = 0U;
  TIM1->CCR2 = 0U;
  TIM1->CCR3 = 0U;
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_8);
  LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_8 | LL_GPIO_PIN_9 | LL_GPIO_PIN_10);
  LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_0 | LL_GPIO_PIN_1);
}
bool motor_output_arm(uint32_t now_ms)
{
  (void)now_ms;
  motor_output_stop();
  return false;
}
bool motor_output_run(motor_side_t side, int32_t percent, uint32_t duration_ms, uint32_t now_ms)
{
  (void)side;
  (void)percent;
  (void)duration_ms;
  (void)now_ms;
  motor_output_stop();
  return false;
}
bool motor_output_run_pair(int32_t left, int32_t right, uint32_t duration_ms, uint32_t now_ms)
{
  (void)left;
  (void)right;
  (void)duration_ms;
  (void)now_ms;
  motor_output_stop();
  return false;
}
bool motor_output_set_percent(int32_t percent, uint32_t now_ms)
{
  (void)percent;
  (void)now_ms;
  motor_output_stop();
  return false;
}
bool motor_output_set_pair(int32_t left, int32_t right, uint32_t now_ms)
{
  (void)left;
  (void)right;
  (void)now_ms;
  motor_output_stop();
  return false;
}
bool motor_output_set_pump(uint32_t percent, uint32_t now_ms)
{
  (void)now_ms;
  motor_output_stop();
  return percent == 0U;
}
void motor_output_poll(uint32_t now_ms)
{
  (void)now_ms;
  motor_output_stop();
}
bool motor_output_fault_active(void)
{
  return false;
}
bool motor_output_is_armed(void)
{
  return false;
}
