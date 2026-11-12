#ifndef MOPBOT_BOARD_CONFIG_H
#define MOPBOT_BOARD_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include "stm32g0xx.h"
#include "stm32g0xx_ll_gpio.h"

typedef struct
{
  GPIO_TypeDef *port;
  uint32_t pin_mask;
  uint32_t alternate_function;
} board_encoder_pin_t;

typedef struct
{
  bool enabled;
  TIM_TypeDef *timer;
  board_encoder_pin_t channel_a;
  board_encoder_pin_t channel_b;
  uint32_t counts_per_wheel_revolution;
  int32_t forward_sign;
} board_encoder_config_t;

extern const board_encoder_config_t board_left_encoder;
extern const board_encoder_config_t board_right_encoder;

#endif
