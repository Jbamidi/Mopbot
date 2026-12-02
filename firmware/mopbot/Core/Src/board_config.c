#include "board_profile.h"
#include "board_config.h"
const board_encoder_config_t board_left_encoder = {
    .enabled = true,
    .timer = TIM2,
    .channel_a = {.port = GPIOA, .pin_mask = LL_GPIO_PIN_0, .alternate_function = LL_GPIO_AF_2},
    .channel_b = {.port = GPIOA, .pin_mask = LL_GPIO_PIN_1, .alternate_function = LL_GPIO_AF_2},
    .counts_per_wheel_revolution = 8384U,
#if MOPBOT_BOARD_D
    .forward_sign = -1
#else
    .forward_sign = 1
#endif
};

const board_encoder_config_t board_right_encoder = {
    .enabled = true,
    .timer = TIM3,
    .channel_a = {.port = GPIOA, .pin_mask = LL_GPIO_PIN_6, .alternate_function = LL_GPIO_AF_1},
    .channel_b = {.port = GPIOA, .pin_mask = LL_GPIO_PIN_7, .alternate_function = LL_GPIO_AF_1},
    .counts_per_wheel_revolution = 8384U,
    .forward_sign = 1};
