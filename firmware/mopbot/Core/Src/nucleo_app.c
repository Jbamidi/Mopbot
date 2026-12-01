#include "nucleo_app.h"
#include "main.h"
#include "usart.h"
#include "stm32g0xx_it.h"
#include "watchdog.h"
#include "motor_output.h"
#include "encoder.h"
#include "speed_controller.h"
#include "motor_command.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#if !defined(MOPBOT_NUCLEO_G071RB)
#error Nucleo_app_requires_Nucleo_build
#endif
static bool blink = true;
static bool streaming;
static uint32_t stream_index;
static uint32_t last_led_ms;
static uint32_t last_loop_ms;
static uint32_t maximum_gap_ms;
static bool watchdog_test;
static uint32_t watchdog_requested_ms;
static bool frame_active;
static bool frame_discard;
static uint32_t frame_started_ms;
static uint32_t frame_length;
static char frame[80];
static void queue_status(uint32_t now_ms)
{
  char message[192];
  int length = snprintf(
      message, sizeof(message),
      "NUCLEO UPTIME=%lu ms CLOCK=%lu Hz MAX_LOOP_GAP=%lu ms WD_RESET=%u LOCKED=1 ARMED=%u MOE=%u PWM=%lu,%lu,%lu\r\n",
      (unsigned long)now_ms, (unsigned long)SystemCoreClock, (unsigned long)maximum_gap_ms,
      (unsigned)watchdog_was_reset(), (unsigned)motor_output_is_armed(),
      (unsigned)((TIM1->BDTR & TIM_BDTR_MOE) != 0U), (unsigned long)TIM1->CCR1, (unsigned long)TIM1->CCR2,
      (unsigned long)TIM1->CCR3);
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}
static void core_checks(void)
{
  uint32_t failures = 0U;
  encoder_t encoder;
  encoder_measurement_t measurement;
  if (encoder_init(&encoder, 8384U, 1, 16U) != ENCODER_OK)
  {
    failures |= 1U;
  }
  if (encoder_update(&encoder, 65530U, 100U, &measurement) != ENCODER_FIRST_SAMPLE)
  {
    failures |= 2U;
  }
  if (encoder_update(&encoder, 4U, 200U, &measurement) != ENCODER_OK || measurement.delta_counts != 10 || measurement.elapsed_ms != 100U)
  {
    failures |= 4U;
  }
  if (encoder_update(&encoder, 65530U, 300U, &measurement) != ENCODER_OK || measurement.delta_counts != -10)
  {
    failures |= 8U;
  }
  speed_controller_t controller;
  float output;
  if (!speed_controller_init(&controller, 1.0f, 0.5f, 30.0f) || !speed_controller_update(&controller, 10.0f, 0.0f, 100U, &output) || !isfinite(output) || output <= 0.0f || output > 30.0f)
  {
    failures |= 16U;
  }
  if (!speed_controller_update(&controller, 10.0f, 100.0f, 100U, &output) || output != 0.0f)
  {
    failures |= 32U;
  }
  motor_drive_command_t command;
  if (!motor_drive_command_parse("B 10 -10", &command) || command.left_rpm != 10 || command.right_rpm != -10)
  {
    failures |= 64U;
  }
  if (motor_drive_command_parse("B 31 0", &command))
  {
    failures |= 128U;
  }
  if (motor_output_arm(uptime_ms()) || motor_output_is_armed())
  {
    failures |= 256U;
  }
  char message[96];
  int length =
      snprintf(message, sizeof(message), "CORE CHECKS=9 FAIL_MASK=0x%lx; ACTUATOR LOCK CHECK INCLUDED\r\n",
               (unsigned long)failures);
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}
static void poll_stream(void)
{
  if (!streaming)
  {
    return;
  }
  if (stream_index >= 16U)
  {
    if (debug_uart_write("TX DONE: 16 NUMBERED LINES QUEUED\r\n"))
    {
      streaming = false;
    }
    return;
  }
  char message[96];
  int length =
      snprintf(message, sizeof(message), "TX %02lu 0123456789 abcdefghijklmnopqrstuvwxyz 0123456789\r\n",
               (unsigned long)stream_index);
  if (length > 0 && (size_t)length < sizeof(message) && debug_uart_write(message))
  {
    ++stream_index;
  }
}
static void complete_frame(uint32_t now_ms)
{
  frame[frame_length] = '\0';
  if (strcmp(frame, "WD") == 0)
  {
    if (debug_uart_write("WATCHDOG TEST: REFRESH WILL STOP; EXPECT RESET AND WD_RESET=1\r\n"))
    {
      watchdog_test = true;
      watchdog_requested_ms = now_ms;
      streaming = false;
    }
  }
  else if (frame[0] == 'E' && frame[1] == ' ')
  {
    char message[100];
    int length = snprintf(message, sizeof(message), "ECHO %s\r\n", frame + 2);
    if (length > 0 && (size_t)length < sizeof(message))
    {
      (void)debug_uart_write(message);
    }
  }
  else
  {
    (void)debug_uart_write("FRAME REJECTED\r\n");
  }
}
static void poll_commands(uint32_t now_ms)
{
  if (debug_uart_take_stop())
  {
    streaming = false;
    watchdog_test = false;
    frame_active = false;
    frame_discard = false;
    frame_length = 0U;
    motor_output_stop();
    (void)debug_uart_write("STOP; ACTUATORS REMAIN LOCKED\r\n");
    return;
  }
  if (debug_uart_take_rx_error())
  {
    frame_active = true;
    frame_discard = true;
    frame_length = 0U;
    (void)debug_uart_write("RX ERROR; SEND NEWLINE TO RECOVER\r\n");
    return;
  }
  if (frame_active && !frame_discard && (uint32_t)(now_ms - frame_started_ms) >= 2000U)
  {
    frame_discard = true;
  }
  uint8_t byte;
  if (!debug_uart_read(&byte))
  {
    return;
  }
  if (frame_active)
  {
    if (byte == '\r' || byte == '\n')
    {
      if (!frame_discard)
      {
        complete_frame(now_ms);
      }
      else
      {
        (void)debug_uart_write("FRAME DISCARDED\r\n");
      }
      frame_active = false;
      frame_discard = false;
      frame_length = 0U;
    }
    else if (!frame_discard)
    {
      if (byte < 32U || byte > 126U || frame_length >= sizeof(frame) - 1U)
      {
        frame_discard = true;
      }
      else
      {
        frame[frame_length++] = (char)byte;
      }
    }
    return;
  }
  if (byte == ':' && !watchdog_test)
  {
    frame_active = true;
    frame_discard = false;
    frame_length = 0U;
    frame_started_ms = now_ms;
  }
  else if (byte == '?' && !watchdog_test)
  {
    (void)debug_uart_write(
        "NUCLEO USB-ONLY: T/Q status; L LED toggle; B blink; R core checks; U TX stream; :E text + newline echo; :WD + newline watchdog reset test; S cancel/stop; MOTOR COMMANDS DISABLED\r\n");
  }
  else if ((byte == 'T' || byte == 'Q') && !watchdog_test)
  {
    queue_status(now_ms);
  }
  else if (byte == 'L' && !watchdog_test)
  {
    blink = false;
    LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);
    (void)debug_uart_write("LED TOGGLED; AUTO BLINK OFF\r\n");
  }
  else if (byte == 'B' && !watchdog_test)
  {
    blink = true;
    last_led_ms = now_ms;
    (void)debug_uart_write("LED BLINK ON: TOGGLE EACH 500ms\r\n");
  }
  else if (byte == 'R' && !watchdog_test)
  {
    core_checks();
  }
  else if (byte == 'U' && !watchdog_test && !streaming)
  {
    stream_index = 0U;
    streaming = true;
  }
  else if (byte != '\r' && byte != '\n' && byte != ' ')
  {
    (void)debug_uart_write("COMMAND REJECTED; NUCLEO DIAGNOSTICS ONLY\r\n");
  }
}
void nucleo_app_run(void)
{
  LL_GPIO_ResetOutputPin(GPIOA, LL_GPIO_PIN_5);
  LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_5, LL_GPIO_MODE_OUTPUT);
  LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_5, LL_GPIO_PULL_NO);
  LL_GPIO_SetPinOutputType(GPIOA, LL_GPIO_PIN_5, LL_GPIO_OUTPUT_PUSHPULL);
  LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_5, LL_GPIO_SPEED_FREQ_LOW);
  if (!watchdog_start())
  {
    Error_Handler();
  }
  (void)debug_uart_write("MOPBOT NUCLEO-G071RB USB TEST; PA2/PA3 UART; ACTUATORS LOCKED; ? HELP\r\n");
  queue_status(uptime_ms());
  last_led_ms = uptime_ms();
  last_loop_ms = last_led_ms;
  while (1)
  {
    const uint32_t now_ms = uptime_ms();
    const uint32_t gap = now_ms - last_loop_ms;
    if (gap > maximum_gap_ms)
    {
      maximum_gap_ms = gap;
    }
    last_loop_ms = now_ms;
    motor_output_poll(now_ms);
    poll_commands(now_ms);
    poll_stream();
    if (blink && (uint32_t)(now_ms - last_led_ms) >= 500U)
    {
      last_led_ms = now_ms;
      LL_GPIO_TogglePin(GPIOA, LL_GPIO_PIN_5);
    }
    if (watchdog_test && (uint32_t)(now_ms - watchdog_requested_ms) >= 50U)
    {
      motor_output_stop();
      while (1)
      {
      }
    }
    watchdog_refresh();
  }
}
