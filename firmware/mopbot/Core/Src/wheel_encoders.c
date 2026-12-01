#include "wheel_encoders.h"
#include "board_config.h"
#include "motor_output.h"
#include "stm32g0xx_ll_bus.h"

static encoder_t left_encoder;
static encoder_t right_encoder;
static wheel_encoder_snapshot_t snapshot;

static bool configure_pin(const board_encoder_pin_t *pin)
{
  if (pin->port != GPIOA || pin->pin_mask == 0U || pin->alternate_function > 15U)
  {
    return false;
  }
  LL_GPIO_SetPinPull(pin->port, pin->pin_mask, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinSpeed(pin->port, pin->pin_mask, LL_GPIO_SPEED_FREQ_LOW);
  LL_GPIO_SetPinOutputType(pin->port, pin->pin_mask, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetAFPin_0_7(pin->port, pin->pin_mask, pin->alternate_function);
  LL_GPIO_SetPinMode(pin->port, pin->pin_mask, LL_GPIO_MODE_ALTERNATE);
  return true;
}

static bool configure_timer(const board_encoder_config_t *config)
{
  if (!config->enabled || (config->timer != TIM2 && config->timer != TIM3) || !configure_pin(&config->channel_a) || !configure_pin(&config->channel_b))
  {
    return false;
  }

  TIM_TypeDef *timer = config->timer;
  timer->CR1 = 0U;
  timer->PSC = 0U;
  if (timer == TIM2)
  {
    timer->ARR = UINT32_MAX;
  }
  else
  {
    timer->ARR = UINT16_MAX;
  }
  timer->CCER = 0U;
  timer->CCMR1 = TIM_CCMR1_CC1S_0 | TIM_CCMR1_CC2S_0;
  timer->SMCR = TIM_SMCR_SMS_0 | TIM_SMCR_SMS_1;
  timer->EGR = TIM_EGR_UG;
  timer->CNT = 0U;
  timer->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E;
  timer->CR1 = TIM_CR1_CEN;
  return true;
}

bool wheel_encoders_init(void)
{
  if (encoder_init(&left_encoder, board_left_encoder.counts_per_wheel_revolution, board_left_encoder.forward_sign, 32U) != ENCODER_OK)
  {
    return false;
  }
  if (encoder_init(&right_encoder, board_right_encoder.counts_per_wheel_revolution, board_right_encoder.forward_sign, 16U) != ENCODER_OK)
  {
    return false;
  }

  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2 | LL_APB1_GRP1_PERIPH_TIM3);
  if (!configure_timer(&board_left_encoder) || !configure_timer(&board_right_encoder))
  {
    return false;
  }

  snapshot = (wheel_encoder_snapshot_t){0};
  return true;
}

bool wheel_encoders_set_signs(int32_t left_sign, int32_t right_sign)
{
  if (motor_output_is_armed() || (left_sign != 1 && left_sign != -1) || (right_sign != 1 && right_sign != -1))
  {
    return false;
  }
  if (encoder_init(&left_encoder, board_left_encoder.counts_per_wheel_revolution, left_sign, 32U) != ENCODER_OK || encoder_init(&right_encoder, board_right_encoder.counts_per_wheel_revolution, right_sign, 16U) != ENCODER_OK)
  {
    return false;
  }
  snapshot =
      (wheel_encoder_snapshot_t){.left_status = ENCODER_FIRST_SAMPLE, .right_status = ENCODER_FIRST_SAMPLE};
  return true;
}

void wheel_encoders_sample(uint32_t now_ms)
{
  snapshot.sample_ms = now_ms;
  snapshot.left_status = encoder_update(&left_encoder, board_left_encoder.timer->CNT, now_ms, &snapshot.left);
  snapshot.right_status =
      encoder_update(&right_encoder, board_right_encoder.timer->CNT, now_ms, &snapshot.right);
}

wheel_encoder_snapshot_t wheel_encoders_snapshot(void)
{
  return snapshot;
}
