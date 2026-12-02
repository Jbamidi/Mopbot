#include "board_profile.h"
#include "operator_input.h"
#include "main.h"
#include "robot_control.h"
#include "board_hardware.h"
static bool pressed;
static bool releasing;
static uint32_t release_ms;
void operator_input_init(void)
{
#if defined(MOPBOT_NUCLEO_HARDWARE)
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOB);
#else
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOD);
#endif
#if MOPBOT_BOARD_D
  LL_GPIO_SetPinPull(BOARD_STOP_PORT, BOARD_STOP_PIN, LL_GPIO_PULL_NO);
#else
  LL_GPIO_SetPinPull(BOARD_STOP_PORT, BOARD_STOP_PIN, LL_GPIO_PULL_UP);
#endif
  LL_GPIO_SetPinMode(BOARD_STOP_PORT, BOARD_STOP_PIN, LL_GPIO_MODE_INPUT);
  pressed = LL_GPIO_IsInputPinSet(BOARD_STOP_PORT, BOARD_STOP_PIN) == 0U;
  releasing = false;
}
void operator_input_poll(uint32_t now_ms)
{
  if (LL_GPIO_IsInputPinSet(BOARD_STOP_PORT, BOARD_STOP_PIN) == 0U)
  {
    pressed = true;
    releasing = false;
  }
  else if (pressed)
  {
    if (!releasing)
    {
      releasing = true;
      release_ms = now_ms;
    }
    else if ((uint32_t)(now_ms - release_ms) >= 20U)
    {
      pressed = false;
      releasing = false;
    }
  }
  if (pressed)
  {
    robot_control_stop();
  }
}
bool operator_input_stop_active(void)
{
  return pressed || LL_GPIO_IsInputPinSet(BOARD_STOP_PORT, BOARD_STOP_PIN) == 0U;
}
