#include "motor_output.h"
#include "stm32g0xx.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"
#include "stm32g0xx_ll_rcc.h"
#include "board_hardware.h"

static bool initialized;
static bool armed;
static bool running;
static uint32_t armed_ms;
static uint32_t stop_ms;
static motor_side_t active_side;
static bool active_forward;
static bool paired;
static int32_t left_direction;
static int32_t right_direction;

static void configure_output(GPIO_TypeDef *port, uint32_t pin)
{
  LL_GPIO_ResetOutputPin(port, pin);
  LL_GPIO_SetPinPull(port, pin, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinOutputType(port, pin, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_OUTPUT);
}

static void configure_fault_input(GPIO_TypeDef *port, uint32_t pin)
{
  LL_GPIO_SetPinPull(port, pin, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_INPUT);
}

bool motor_output_init(void)
{
  armed = false;
  running = false;
  initialized = false;
  paired = false;
  left_direction = 0;
  right_direction = 0;
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOB | LL_IOP_GRP1_PERIPH_GPIOC |
                          LL_IOP_GRP1_PERIPH_GPIOD);
  configure_output(GPIOC, LL_GPIO_PIN_8);
  configure_output(GPIOD, LL_GPIO_PIN_0);
  configure_output(GPIOD, LL_GPIO_PIN_1);
  configure_output(GPIOA, LL_GPIO_PIN_10);
  configure_fault_input(GPIOB, LL_GPIO_PIN_13);
  configure_fault_input(GPIOD, LL_GPIO_PIN_4);
  configure_fault_input(BOARD_PUMP_FAULT_PORT, BOARD_PUMP_FAULT_PIN);
  SYSCFG->CFGR1 |= SYSCFG_CFGR1_UCPD1_STROBE | SYSCFG_CFGR1_UCPD2_STROBE;
  if (SystemCoreClock != 16000000U || LL_RCC_GetAPB1Prescaler() != LL_RCC_APB1_DIV_1)
  {
    return false;
  }
  if ((SYSCFG->CFGR1 & (SYSCFG_CFGR1_PA11_RMP | SYSCFG_CFGR1_PA12_RMP)) != 0U)
  {
    return false;
  }
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM1);
  TIM1->CR1 = 0U;
  TIM1->BDTR = 0U;
  TIM1->CCER = 0U;
  TIM1->PSC = 0U;
  TIM1->ARR = 799U;
  TIM1->CCR1 = 0U;
  TIM1->CCR2 = 0U;
  TIM1->CCR3 = 0U;
  TIM1->CCMR1 = TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1PE | TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2M_2 |
                TIM_CCMR1_OC2PE;
  TIM1->CCMR2 = TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3PE;
  TIM1->EGR = TIM_EGR_UG;
  LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_8, LL_GPIO_AF_2);
  LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_9, LL_GPIO_AF_2);
  LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_8, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_9, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_8, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_9, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinOutputType(GPIOA, LL_GPIO_PIN_8 | LL_GPIO_PIN_9, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_8, LL_GPIO_MODE_ALTERNATE);
  LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);
  LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_10, LL_GPIO_AF_2);
  LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE);
  TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E;
  TIM1->BDTR = TIM_BDTR_MOE;
  TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
  initialized = true;
  return true;
}

bool motor_output_fault_active(void)
{
  if (LL_GPIO_IsInputPinSet(GPIOB, LL_GPIO_PIN_13) == 0U)
  {
    return true;
  }
  if (LL_GPIO_IsInputPinSet(GPIOD, LL_GPIO_PIN_4) == 0U)
  {
    return true;
  }
  if (LL_GPIO_IsInputPinSet(BOARD_PUMP_FAULT_PORT, BOARD_PUMP_FAULT_PIN) == 0U)
  {
    return true;
  }
  return false;
}

void motor_output_stop(void)
{
  TIM1->BDTR &= ~TIM_BDTR_MOE;
  LL_GPIO_ResetOutputPin(GPIOC, LL_GPIO_PIN_8);
  TIM1->CCR1 = 0U;
  TIM1->CCR2 = 0U;
  TIM1->CCR3 = 0U;
  LL_GPIO_ResetOutputPin(GPIOD, LL_GPIO_PIN_0 | LL_GPIO_PIN_1);
  armed = false;
  running = false;
  paired = false;
  left_direction = 0;
  right_direction = 0;
}

bool motor_output_arm(uint32_t now_ms)
{
  if (!initialized || armed || motor_output_fault_active())
  {
    return false;
  }
  TIM1->CCR1 = 0U;
  TIM1->CCR2 = 0U;
  TIM1->CCR3 = 0U;
  TIM1->EGR = TIM_EGR_UG;
  TIM1->BDTR |= TIM_BDTR_MOE;
  LL_GPIO_SetOutputPin(GPIOC, LL_GPIO_PIN_8);
  armed_ms = now_ms;
  armed = true;
  return true;
}

static void apply_percent(motor_side_t side, int32_t signed_percent)
{
  uint32_t magnitude;
  if (signed_percent < 0)
  {
    magnitude = (uint32_t)(-signed_percent);
  }
  else
  {
    magnitude = (uint32_t)signed_percent;
  }
  uint32_t compare = (magnitude * 800U) / 100U;
  uint32_t direction_pin;
  int32_t electrical_percent = signed_percent;
  if (side == MOTOR_LEFT)
  {
    direction_pin = LL_GPIO_PIN_0;
    electrical_percent *= BOARD_LEFT_MOTOR_FORWARD_SIGN;
  }
  else
  {
    direction_pin = LL_GPIO_PIN_1;
  }
  if (electrical_percent > 0)
  {
    LL_GPIO_SetOutputPin(GPIOD, direction_pin);
  }
  else if (electrical_percent < 0)
  {
    LL_GPIO_ResetOutputPin(GPIOD, direction_pin);
  }
  if (side == MOTOR_LEFT)
  {
    TIM1->CCR1 = compare;
  }
  else
  {
    TIM1->CCR2 = compare;
  }
}

static int32_t requested_direction(int32_t percent)
{
  if (percent > 0)
  {
    return 1;
  }
  else if (percent < 0)
  {
    return -1;
  }
  else
  {
    return 0;
  }
}

static bool direction_matches(int32_t previous, int32_t percent)
{
  const int32_t next = requested_direction(percent);
  return previous == 0 || next == 0 || previous == next;
}

static void apply_pair(int32_t left_percent, int32_t right_percent)
{
  if (left_percent <= 0 || right_percent <= 0)
  {
    TIM1->CCR3 = 0U;
  }
  apply_percent(MOTOR_LEFT, left_percent);
  apply_percent(MOTOR_RIGHT, right_percent);
  TIM1->EGR = TIM_EGR_UG;
  if (left_percent != 0)
  {
    left_direction = requested_direction(left_percent);
  }
  if (right_percent != 0)
  {
    right_direction = requested_direction(right_percent);
  }
}

bool motor_output_run_pair(int32_t left_percent, int32_t right_percent, uint32_t duration_ms, uint32_t now_ms)
{
  if (!initialized)
  {
    return false;
  }
  motor_output_poll(now_ms);
  if (!armed || running || motor_output_fault_active())
  {
    motor_output_stop();
    return false;
  }
  if ((uint32_t)(now_ms - armed_ms) < 5U || (uint32_t)(now_ms - armed_ms) >= 10000U)
  {
    return false;
  }
  if (left_percent < -30 || left_percent > 30 || right_percent < -30 || right_percent > 30 || duration_ms == 0U || duration_ms > 1000U)
  {
    return false;
  }
  apply_pair(left_percent, right_percent);
  stop_ms = now_ms + duration_ms;
  paired = true;
  running = true;
  return true;
}

bool motor_output_set_pair(int32_t left_percent, int32_t right_percent, uint32_t now_ms)
{
  if (!initialized)
  {
    return false;
  }
  motor_output_poll(now_ms);
  if (!armed || !running)
  {
    return false;
  }
  if (!paired || left_percent < -30 || left_percent > 30 || right_percent < -30 || right_percent > 30 || !direction_matches(left_direction, left_percent) || !direction_matches(right_direction, right_percent))
  {
    motor_output_stop();
    return false;
  }
  apply_pair(left_percent, right_percent);
  return true;
}

bool motor_output_run(motor_side_t side, int32_t signed_percent, uint32_t duration_ms, uint32_t now_ms)
{
  if (!initialized)
  {
    return false;
  }
  if (!armed || running || motor_output_fault_active())
  {
    motor_output_stop();
    return false;
  }
  if ((uint32_t)(now_ms - armed_ms) < 5U || (uint32_t)(now_ms - armed_ms) >= 10000U)
  {
    return false;
  }
  if ((side != MOTOR_LEFT && side != MOTOR_RIGHT) || signed_percent < -30 || signed_percent > 30 || duration_ms == 0U || duration_ms > 1000U)
  {
    return false;
  }
  paired = false;
  active_side = side;
  active_forward = signed_percent >= 0;
  apply_percent(side, signed_percent);
  stop_ms = now_ms + duration_ms;
  running = true;
  return true;
}

bool motor_output_set_percent(int32_t signed_percent, uint32_t now_ms)
{
  if (!initialized)
  {
    return false;
  }
  motor_output_poll(now_ms);
  if (!armed || !running)
  {
    return false;
  }
  if (paired || signed_percent < -30 || signed_percent > 30 || (signed_percent > 0 && !active_forward) || (signed_percent < 0 && active_forward))
  {
    motor_output_stop();
    return false;
  }
  apply_percent(active_side, signed_percent);
  return true;
}

bool motor_output_set_pump(uint32_t percent, uint32_t now_ms)
{
  if (!initialized)
  {
    return false;
  }
  if (percent == 0U)
  {
    if (TIM1->CCR3 != 0U)
    {
      TIM1->CCR3 = 0U;
      TIM1->EGR = TIM_EGR_UG;
    }
    return true;
  }
  motor_output_poll(now_ms);
  if (!armed || !running || !paired || percent > 30U || left_direction != 1 || right_direction != 1 || TIM1->CCR1 == 0U || TIM1->CCR2 == 0U || (TIM1->BDTR & TIM_BDTR_MOE) == 0U || motor_output_fault_active())
  {
    if (TIM1->CCR3 != 0U)
    {
      TIM1->CCR3 = 0U;
      TIM1->EGR = TIM_EGR_UG;
    }
    return false;
  }
  const uint32_t compare = percent * 800U / 100U;
  if (TIM1->CCR3 != compare)
  {
    TIM1->CCR3 = compare;
    TIM1->EGR = TIM_EGR_UG;
  }
  return true;
}

void motor_output_poll(uint32_t now_ms)
{
  if (!armed)
  {
    return;
  }
  if (motor_output_fault_active() || (uint32_t)(now_ms - armed_ms) >= 10000U)
  {
    motor_output_stop();
    return;
  }
  if (running && (int32_t)(now_ms - stop_ms) >= 0)
  {
    motor_output_stop();
  }
}

bool motor_output_is_armed(void)
{
  return armed;
}
