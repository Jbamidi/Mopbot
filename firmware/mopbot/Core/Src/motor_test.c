#include "board_profile.h"
#include "motor_test.h"
#include "motor_output.h"
#include "usart.h"
#include "wheel_encoders.h"
#include "speed_controller.h"
#include "motor_command.h"
#include "robot_control.h"
#include "drive_test.h"
#include "proximity_sensors.h"
#include "cliff_sensors.h"
#include "power_sensors.h"
#include "wheel_odometry.h"
#include "bringup_command.h"
#include "operator_input.h"
#include "inertial_sensors.h"
#include <math.h>
#include <stdio.h>

#if MOPBOT_BOARD_D
#define MOTOR_TEST_DEFAULT_PERCENT 25
#else
#define MOTOR_TEST_DEFAULT_PERCENT 30
#endif

static speed_controller_t speed_controller;
static float configured_kp = 1.0f;
static float configured_ki = 0.5f;
static bool speed_test_active;
static motor_side_t speed_test_side;
static uint32_t speed_test_started_ms;
static uint32_t last_speed_update_ms;
static uint32_t speed_test_target_rpm;
static char command_buffer[80];
static uint32_t command_length;
static uint32_t command_started_ms;
static bool command_collecting;
static bool command_discard;
static uint32_t last_reported_faults;
static bool last_button_stop;
static bool button_initialized;
static bool demo_button_action;
static uint32_t button_press_ms;

static void cancel_test_requests(void)
{
  drive_test_cancel();
  speed_test_active = false;
  speed_test_target_rpm = 0U;
  speed_controller_reset(&speed_controller);
  if (command_collecting)
  {
    command_discard = true;
    command_length = 0U;
  }
}

static void stop_speed_test(const char *message)
{
  robot_control_stop();
  cancel_test_requests();
  (void)debug_uart_write(message);
}

static void fail_speed_test(robot_fault_t fault, const char *message)
{
  robot_control_trip_fault(fault);
  cancel_test_requests();
  (void)debug_uart_write(message);
}

static bool start_speed_test(motor_side_t side, uint32_t target_rpm, uint32_t now_ms)
{
  if (speed_test_active || (side != MOTOR_LEFT && side != MOTOR_RIGHT) || target_rpm == 0U || target_rpm > MOTOR_SPEED_TEST_MAX_RPM)
  {
    return false;
  }
  const wheel_encoder_snapshot_t snapshot = wheel_encoders_snapshot();
  encoder_status_t status;
  if (side == MOTOR_LEFT)
  {
    status = snapshot.left_status;
  }
  else
  {
    status = snapshot.right_status;
  }
  if (status != ENCODER_OK || (uint32_t)(now_ms - snapshot.sample_ms) > 250U || !speed_controller_init(&speed_controller, configured_kp, configured_ki, 30.0f))
  {
    return false;
  }
  if (!robot_control_begin_test(side, 0, 1000U, now_ms))
  {
    return false;
  }
  if (!robot_control_request_speed(side, (float)target_rpm))
  {
    fail_speed_test(ROBOT_FAULT_CONTROL, "SPEED REQUEST REJECTED; MOTOR STOPPED\r\n");
    return false;
  }
  speed_test_side = side;
  speed_test_target_rpm = target_rpm;
  speed_test_started_ms = now_ms;
  last_speed_update_ms = now_ms;
  speed_test_active = true;
  return true;
}

static void report_control(const encoder_measurement_t *measurement, int32_t percent)
{
  if (measurement->rpm > 214748352.0f || measurement->rpm < -214748352.0f)
  {
    return;
  }
  int32_t rpm_tenths = (int32_t)(measurement->rpm * 10.0f);
  const char *sign = "+";
  if (rpm_tenths < 0)
  {
    sign = "-";
    rpm_tenths = -rpm_tenths;
  }
  char side;
  if (speed_test_side == MOTOR_LEFT)
  {
    side = 'L';
  }
  else
  {
    side = 'R';
  }
  char message[96];
  int length = snprintf(message, sizeof(message), "RUN %c target=%lu rpm=%s%ld.%ld pwm=%ld%%\r\n", side,
                        (unsigned long)speed_test_target_rpm, sign, (long)(rpm_tenths / 10),
                        (long)(rpm_tenths % 10), (long)percent);
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}

void motor_test_update_speed(uint32_t now_ms)
{
  const wheel_encoder_snapshot_t paired_feedback = wheel_encoders_snapshot();
  drive_test_update(&paired_feedback, now_ms);
  if (!speed_test_active)
  {
    return;
  }
  robot_control_poll(now_ms);
  if (!robot_control_is_armed())
  {
    cancel_test_requests();
    return;
  }
  const wheel_encoder_snapshot_t snapshot = wheel_encoders_snapshot();
  encoder_measurement_t measurement;
  encoder_status_t status;
  if (speed_test_side == MOTOR_LEFT)
  {
    measurement = snapshot.left;
    status = snapshot.left_status;
  }
  else
  {
    measurement = snapshot.right;
    status = snapshot.right_status;
  }
  if (status != ENCODER_OK)
  {
    fail_speed_test(ROBOT_FAULT_ENCODER, "ENCODER ERROR; MOTOR STOPPED\r\n");
    return;
  }
  if ((uint32_t)(now_ms - speed_test_started_ms) < measurement.elapsed_ms)
  {
    return;
  }
  if (measurement.rpm < -1.0f)
  {
    fail_speed_test(ROBOT_FAULT_ENCODER, "ENCODER DIRECTION MISMATCH; MOTOR STOPPED\r\n");
    return;
  }
  float percent;
  if (!speed_controller_update(&speed_controller, (float)speed_test_target_rpm, measurement.rpm, measurement.elapsed_ms, &percent))
  {
    fail_speed_test(ROBOT_FAULT_CONTROL, "SPEED UPDATE INVALID; MOTOR STOPPED\r\n");
    return;
  }
  int32_t rounded_percent;
  if (percent >= 0.0f)
  {
    rounded_percent = (int32_t)(percent + 0.5f);
  }
  else
  {
    rounded_percent = (int32_t)(percent - 0.5f);
  }
  if (!robot_control_set_percent(rounded_percent, now_ms))
  {
    fail_speed_test(ROBOT_FAULT_CONTROL, "SPEED OUTPUT REJECTED; MOTOR STOPPED\r\n");
    return;
  }
  last_speed_update_ms = now_ms;
  report_control(&measurement, rounded_percent);
}

static const char *encoder_status_text(encoder_status_t status)
{
  if (status == ENCODER_OK)
  {
    return "OK";
  }
  else if (status == ENCODER_FIRST_SAMPLE)
  {
    return "FIRST_SAMPLE";
  }
  else if (status == ENCODER_NOT_CONFIGURED)
  {
    return "NOT_CONFIGURED";
  }
  else if (status == ENCODER_AMBIGUOUS_DELTA)
  {
    return "AMBIGUOUS_DELTA";
  }
  else
  {
    return "INVALID_SAMPLE";
  }
}

static void report_speed(void)
{
  const wheel_encoder_snapshot_t snapshot = wheel_encoders_snapshot();
  if (snapshot.left.rpm > 214748352.0f || snapshot.left.rpm < -214748352.0f || snapshot.right.rpm > 214748352.0f || snapshot.right.rpm < -214748352.0f)
  {
    (void)debug_uart_write("SPEED OUT OF DISPLAY RANGE\r\n");
    return;
  }
  int32_t left_rpm_tenths = (int32_t)(snapshot.left.rpm * 10.0f);
  int32_t right_rpm_tenths = (int32_t)(snapshot.right.rpm * 10.0f);
  const char *left_sign = "+";
  const char *right_sign = "+";
  if (left_rpm_tenths < 0)
  {
    left_sign = "-";
    left_rpm_tenths = -left_rpm_tenths;
  }
  if (right_rpm_tenths < 0)
  {
    right_sign = "-";
    right_rpm_tenths = -right_rpm_tenths;
  }
  char message[192];
  int length = snprintf(
      message, sizeof(message),
      "L rpm=%s%ld.%ld dc=%ld dt=%lums status=%s\r\nR rpm=%s%ld.%ld dc=%ld dt=%lums status=%s\r\n", left_sign,
      (long)(left_rpm_tenths / 10), (long)(left_rpm_tenths % 10), (long)snapshot.left.delta_counts,
      (unsigned long)snapshot.left.elapsed_ms, encoder_status_text(snapshot.left_status), right_sign,
      (long)(right_rpm_tenths / 10), (long)(right_rpm_tenths % 10), (long)snapshot.right.delta_counts,
      (unsigned long)snapshot.right.elapsed_ms, encoder_status_text(snapshot.right_status));
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}

static void report_counts(void)
{
  char message[160];
  unsigned int fault = 0U;
  if (motor_output_fault_active())
  {
    fault = 1U;
  }
#if MOPBOT_BOARD_D
  const wheel_encoder_snapshot_t feedback = wheel_encoders_snapshot();
  int length = snprintf(message, sizeof(message), "TIM2=%ld TIM3=%ld ADVISORY L_DC=%ld R_DC=%ld L_STATUS=%u R_STATUS=%u DRIVER=%u\r\n", (long)(int32_t)TIM2->CNT, (long)(int16_t)TIM3->CNT, (long)feedback.left.delta_counts, (long)feedback.right.delta_counts, (unsigned)feedback.left_status, (unsigned)feedback.right_status, fault);
#else
  int length = snprintf(message, sizeof(message), "TIM2=%ld TIM3=%ld FAULT=%u\r\n", (long)(int32_t)TIM2->CNT,
                        (long)(int16_t)TIM3->CNT, fault);
#endif
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}

static void reply(bool success, const char *accepted)
{
  if (success)
  {
    (void)debug_uart_write(accepted);
  }
  else
  {
    (void)debug_uart_write("COMMAND REJECTED\r\n");
  }
}

static void report_robot_state(void)
{
  const robot_state_t robot = robot_control_snapshot();
  char message[80];
  int length = snprintf(message, sizeof(message), "STATE=%s FAULTS=0x%08lx\r\n",
                        robot_state_mode_name(robot.mode), (unsigned long)robot.faults);
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}

static void report_proximity(uint32_t now_ms)
{
  const proximity_t sensors = proximity_sensors_snapshot();
  char message[224];
  int length = snprintf(
      message, sizeof(message),
      "BUMPER L=%u R=%u TOF L=%u/%u C=%u/%u R=%u/%u mm/status VALID=%u,%u,%u NO_TARGET=%u,%u,%u BLOCKED=%u,%u,%u AGE=%lu,%lu,%lu ms FAULTS=0x%lx\r\n",
      (unsigned)sensors.bumper_pressed[0], (unsigned)sensors.bumper_pressed[1],
      (unsigned)sensors.ranges[0].distance_mm, (unsigned)sensors.ranges[0].range_status,
      (unsigned)sensors.ranges[1].distance_mm, (unsigned)sensors.ranges[1].range_status,
      (unsigned)sensors.ranges[2].distance_mm, (unsigned)sensors.ranges[2].range_status,
      (unsigned)sensors.ranges[0].valid, (unsigned)sensors.ranges[1].valid, (unsigned)sensors.ranges[2].valid,
      (unsigned)sensors.ranges[0].no_target, (unsigned)sensors.ranges[1].no_target, (unsigned)sensors.ranges[2].no_target,
      (unsigned)sensors.ranges[0].blocked, (unsigned)sensors.ranges[1].blocked, (unsigned)sensors.ranges[2].blocked,
      (unsigned long)(now_ms - sensors.ranges[0].sample_ms),
      (unsigned long)(now_ms - sensors.ranges[1].sample_ms),
      (unsigned long)(now_ms - sensors.ranges[2].sample_ms), (unsigned long)proximity_sensors_faults(now_ms));
  if (length > 0 && (size_t)length < sizeof(message))
  {
    (void)debug_uart_write(message);
  }
}

static bool clear_robot_fault(uint32_t now_ms)
{
  const robot_state_t robot = robot_control_snapshot();
  const wheel_encoder_snapshot_t snapshot = wheel_encoders_snapshot();
  bool feedback_valid = true;
  if ((robot.faults & (ROBOT_FAULT_ENCODER | ROBOT_FAULT_CONTROL)) != 0U && (snapshot.left_status != ENCODER_OK || snapshot.right_status != ENCODER_OK))
  {
    feedback_valid = false;
  }
  if ((uint32_t)(now_ms - snapshot.sample_ms) > 250U)
  {
    feedback_valid = false;
  }
  return robot_control_clear_fault(feedback_valid, now_ms);
}

static void reject_buffered_command(void)
{
  command_discard = true;
  command_length = 0U;
  (void)debug_uart_write("COMMAND REJECTED\r\n");
}

static void receive_buffered_command(uint8_t byte, uint32_t now_ms)
{
  if (byte == '\r' || byte == '\n')
  {
    if (!command_discard)
    {
      command_buffer[command_length] = '\0';
      int32_t values[6];
      if (MOPBOT_BOARD_D && (command_buffer[0] == 'C' || command_buffer[0] == 'G' || command_buffer[0] == 'M' || command_buffer[0] == 'B' || command_buffer[0] == 'L' || command_buffer[0] == 'R'))
      {
        (void)debug_uart_write("BOARD D: use :P L% R% ms; RPM control and odometry disabled\r\n");
      }
      else if (command_buffer[0] == 'D')
      {
        const bool accepted = bringup_parse_values(command_buffer, 'D', values, 2U) &&
                              wheel_encoders_set_signs(values[0], values[1]);
        if (accepted)
        {
          (void)wheel_odometry_reset();
        }
        reply(accepted, "ENCODER SIGNS SET; WAIT FOR TWO SAMPLES\r\n");
      }
      else if (command_buffer[0] == 'C')
      {
        const bool parsed = bringup_parse_values(command_buffer, 'C', values, 2U);
        const bool accepted =
            parsed && !speed_test_active && !robot_control_is_armed() &&
            drive_test_configure_gains((float)values[0] / 1000.0f, (float)values[1] / 1000.0f);
        if (accepted)
        {
          configured_kp = (float)values[0] / 1000.0f;
          configured_ki = (float)values[1] / 1000.0f;
        }
        reply(accepted, "PI GAINS SET\r\n");
      }
      else if (command_buffer[0] == 'P')
      {
        reply(bringup_parse_values(command_buffer, 'P', values, 3U) &&
                  robot_control_begin_drive_test(values[0], values[1], (uint32_t)values[2], now_ms),
              "BOUNDED PAIR PWM ACCEPTED\r\n");
      }
      else if (command_buffer[0] == 'E')
      {
        if (!bringup_parse_values(command_buffer, 'E', values, 6U))
        {
          reply(false, "");
        }
        else
        {
          const power_limits_t limits = {.minimum_mv = (uint32_t)values[0],
                                         .maximum_mv = (uint32_t)values[1],
                                         .left_limit_ma = (uint32_t)values[2],
                                         .right_limit_ma = (uint32_t)values[3],
                                         .pump_limit_ma = (uint32_t)values[4],
                                         .reference_mv = (uint32_t)values[5]};
          reply(power_sensors_configure(&limits), "POWER LIMITS SET; WAIT FOR FRESH SAMPLE\r\n");
        }
      }
      else if (command_buffer[0] == 'G')
      {
        reply(bringup_parse_values(command_buffer, 'G', values, 2U) &&
                  wheel_odometry_configure((uint32_t)values[0], (uint32_t)values[1]),
              "GEOMETRY SET; POSE ZEROED\r\n");
      }
      else if (command_buffer[0] == 'M')
      {
        const wheel_odometry_snapshot_t pose = wheel_odometry_snapshot(now_ms);
        drive_wheel_request_t request;
        const wheel_encoder_snapshot_t feedback = wheel_encoders_snapshot();
        const bool parsed = bringup_parse_values(command_buffer, 'M', values, 2U);
        const bool bounded =
            parsed && values[0] >= -100 && values[0] <= 100 && values[1] >= -1000 && values[1] <= 1000;
        reply(bounded && pose.configured &&
                  differential_drive_wheel_request(&pose.geometry, (float)values[0] / 1000.0f,
                                                   (float)values[1] / 1000.0f, &request) &&
                  drive_test_start(request.left_rpm, request.right_rpm, 1000U, &feedback, now_ms),
              "BODY MOTION UP TO 1000ms\r\n");
      }
      else if (command_buffer[0] == 'B')
      {
        motor_drive_command_t command;
        const wheel_encoder_snapshot_t feedback = wheel_encoders_snapshot();
        if (!motor_drive_command_parse(command_buffer, &command) || !drive_test_start((float)command.left_rpm, (float)command.right_rpm, 1000U, &feedback, now_ms))
        {
          (void)debug_uart_write("COMMAND REJECTED\r\n");
        }
        else
        {
          char message[80];
          int length = snprintf(message, sizeof(message), "B L=%ld R=%ld RPM 1000ms\r\n",
                                (long)command.left_rpm, (long)command.right_rpm);
          if (length > 0 && (size_t)length < sizeof(message))
          {
            (void)debug_uart_write(message);
          }
        }
      }
      else
      {
        motor_speed_command_t command;
        if (!motor_speed_command_parse(command_buffer, &command) || !start_speed_test(command.side, command.target_rpm, now_ms))
        {
          (void)debug_uart_write("COMMAND REJECTED\r\n");
        }
        else
        {
          char side;
          if (command.side == MOTOR_LEFT)
          {
            side = 'L';
          }
          else
          {
            side = 'R';
          }
          char message[64];
          int length = snprintf(message, sizeof(message), "%c +%lu RPM 1000ms\r\n", side,
                                (unsigned long)command.target_rpm);
          if (length > 0 && (size_t)length < sizeof(message))
          {
            (void)debug_uart_write(message);
          }
        }
      }
    }
    command_collecting = false;
    command_discard = false;
    command_length = 0U;
    return;
  }
  if (command_discard)
  {
    return;
  }
  if ((byte < '0' || byte > '9') && (byte < 'A' || byte > 'Z') && byte != '+' && byte != '-' && byte != ' ')
  {
    reject_buffered_command();
    return;
  }
  if (command_length >= sizeof(command_buffer) - 1U)
  {
    reject_buffered_command();
    return;
  }
  command_buffer[command_length] = (char)byte;
  command_length++;
}

void motor_test_poll(uint32_t now_ms)
{
  const bool button_stop = operator_input_stop_active();
  if (debug_uart_take_stop())
  {
    demo_button_action = false;
    last_button_stop = button_stop;
    button_initialized = true;
    stop_speed_test("MOTOR STOPPED\r\n");
    command_collecting = false;
    command_discard = false;
    command_length = 0U;
    return;
  }
  if (!button_initialized)
  {
    last_button_stop = button_stop;
    button_initialized = true;
  }
  else if (button_stop != last_button_stop)
  {
    last_button_stop = button_stop;
    const bool was_demo = robot_control_demo_active();
    const bool released = !button_stop && demo_button_action && (uint32_t)(now_ms - button_press_ms) >= 40U;
    demo_button_action = MOPBOT_BOARD_D && button_stop && !was_demo && !robot_control_is_armed();
    button_press_ms = now_ms;
    robot_control_stop();
    cancel_test_requests();
    debug_uart_discard_rx();
    command_collecting = false;
    command_discard = false;
    command_length = 0U;
    if (released)
    {
      if (robot_control_snapshot().faults != 0U)
      {
        reply(clear_robot_fault(now_ms), "FAULT CLEARED; PRESS J17 TO START\r\n");
      }
      else
      {
        reply(robot_control_start_demo(now_ms), "DEMO STARTED\r\n");
      }
    }
    else if (was_demo)
    {
      (void)debug_uart_write("DEMO STOPPED; J17\r\n");
    }
    return;
  }
  const robot_state_t previous = robot_control_snapshot();
  bool was_armed = robot_control_is_armed();
  robot_control_poll(now_ms);
  drive_test_poll(now_ms);
  const robot_state_t current = robot_control_snapshot();
  if (was_armed && !robot_control_is_armed() && !robot_control_demo_active())
  {
    (void)debug_uart_write("MOTOR STOPPED\r\n");
  }
  if (current.mode == ROBOT_FAULT || (robot_state_motion_allowed(&previous) && current.mode == ROBOT_IDLE) || (speed_test_active && !robot_control_is_armed()))
  {
    cancel_test_requests();
  }
  if (current.faults != last_reported_faults)
  {
    report_robot_state();
    last_reported_faults = current.faults;
    if (current.faults != 0U)
    {
      debug_uart_discard_rx();
      command_collecting = false;
      command_discard = false;
      command_length = 0U;
      return;
    }
  }
  if (speed_test_active && (uint32_t)(now_ms - last_speed_update_ms) > 250U)
  {
    fail_speed_test(ROBOT_FAULT_ENCODER, "SPEED FEEDBACK TIMEOUT; MOTOR STOPPED\r\n");
  }
  if (command_collecting && !command_discard && (uint32_t)(now_ms - command_started_ms) >= 2000U)
  {
    reject_buffered_command();
  }
  const uint32_t rx_errors = debug_uart_take_rx_error();
  if (rx_errors != 0U)
  {
    char message[96];
    (void)snprintf(message, sizeof(message), "UART RX ERROR FLAGS=0x%08lx; SEND NEWLINE THEN X\r\n", (unsigned long)rx_errors);
    fail_speed_test(ROBOT_FAULT_UART, message);
    command_collecting = true;
    command_discard = true;
    command_length = 0U;
    return;
  }
  uint8_t command;
  if (!debug_uart_read(&command))
  {
    return;
  }
  if (command == 'S')
  {
    demo_button_action = false;
    stop_speed_test("MOTOR STOPPED\r\n");
    if (command_collecting)
    {
      command_discard = true;
      command_length = 0U;
    }
    return;
  }
  if (robot_control_demo_active() && command != 'H' && command != 'F' && command != 'Q' && command != 'T' && command != 'W' && command != 'N' && command != '?')
  {
    return;
  }
  if (command_collecting)
  {
    receive_buffered_command(command, now_ms);
    return;
  }
  if (command == ':')
  {
    command_collecting = true;
    command_discard = false;
    command_length = 0U;
    command_started_ms = now_ms;
    return;
  }
  if (MOPBOT_BOARD_D && (command == 'C' || command == 'D' || command == 'O' || command == 'Z' || command == 'U' || command == 'V'))
  {
    (void)debug_uart_write("BOARD D: use T for advisory counts, :P for PWM, refill image for pump\r\n");
    return;
  }
  if (command == 'A')
  {
    reply(robot_control_arm(now_ms), "ARMED\r\n");
  }
  else if (command == 'L')
  {
    reply(robot_control_begin_test(MOTOR_LEFT, MOTOR_TEST_DEFAULT_PERCENT, 500U, now_ms), "LEFT PWM 500ms\r\n");
  }
  else if (command == 'l')
  {
    reply(robot_control_begin_test(MOTOR_LEFT, -MOTOR_TEST_DEFAULT_PERCENT, 500U, now_ms), "LEFT PWM 500ms\r\n");
  }
  else if (command == 'R')
  {
    reply(robot_control_begin_test(MOTOR_RIGHT, MOTOR_TEST_DEFAULT_PERCENT, 500U, now_ms), "RIGHT PWM 500ms\r\n");
  }
  else if (command == 'r')
  {
    reply(robot_control_begin_test(MOTOR_RIGHT, -MOTOR_TEST_DEFAULT_PERCENT, 500U, now_ms), "RIGHT PWM 500ms\r\n");
  }
  else if (command == 'C')
  {
    reply(start_speed_test(MOTOR_LEFT, 10U, now_ms), "LEFT +10 RPM 1000ms\r\n");
  }
  else if (command == 'D')
  {
    reply(start_speed_test(MOTOR_RIGHT, 10U, now_ms), "RIGHT +10 RPM 1000ms\r\n");
  }
  else if (command == 'P' && MOPBOT_BOARD_D)
  {
    reply(robot_control_begin_drive_test(25, 25, 1000U, now_ms), "BOTH +25% UP TO 1000ms\r\n");
  }
  else if (command == 'P')
  {
    const wheel_encoder_snapshot_t feedback = wheel_encoders_snapshot();
    reply(drive_test_start(10.0f, 10.0f, 1000U, &feedback, now_ms), "BOTH +10 RPM 1000ms\r\n");
  }
  else if (command == 'U')
  {
    reply(drive_test_is_active() && robot_control_begin_pump_test(30U, 500U, now_ms),
          "PUMP 30% UP TO 500ms\r\n");
  }
  else if (command == 'u')
  {
    robot_control_stop_pump(now_ms);
    (void)debug_uart_write("PUMP OFF\r\n");
  }
  else if (!BOARD_HAS_CLIFF_SENSORS && (command == 'J' || command == 'K'))
  {
    (void)debug_uart_write("CLIFF=DISABLED; NO DROP-OFF DETECTION\r\n");
  }
  else if (command == 'K')
  {
    reply(cliff_sensors_calibrate(now_ms),
          "CLIFF CALIBRATION STARTED; KEEP ON SUPPORTED FLOOR; J FOR RESULT\r\n");
  }
  else if (command == 'J')
  {
    const cliff_t cliffs = cliff_sensors_snapshot();
    char message[224];
    int length = snprintf(
        message, sizeof(message),
        "CLIFF OFF=%u,%u ON=%u,%u CONTRAST=%u,%u BASE=%u,%u CAL=%u BUSY=%u N=%u VALID=%u DROP=%u,%u AGE=%lu FAULT=0x%lx\r\n",
        (unsigned)cliffs.off[0], (unsigned)cliffs.off[1], (unsigned)cliffs.on[0], (unsigned)cliffs.on[1],
        (unsigned)cliffs.contrast[0], (unsigned)cliffs.contrast[1], (unsigned)cliffs.baseline[0],
        (unsigned)cliffs.baseline[1], (unsigned)cliffs.calibrated, (unsigned)cliffs.calibrating,
        (unsigned)cliffs.samples, (unsigned)cliffs.valid, (unsigned)cliffs.detected[0],
        (unsigned)cliffs.detected[1], (unsigned long)(now_ms - cliffs.sample_ms),
        (unsigned long)cliff_sensors_faults(now_ms));
    if (length > 0 && (size_t)length < sizeof(message))
    {
      (void)debug_uart_write(message);
    }
  }
  else if (command == 'Y')
  {
    reply(inertial_sensors_init(), "INERTIAL INIT OK; WAIT FOR SAMPLES\r\n");
  }
  else if (command == 'N')
  {
    const inertial_snapshot_t inertial = inertial_sensors_snapshot(now_ms);
    char message[224];
#if MOPBOT_BOARD_D
    int length = snprintf(message, sizeof(message), "IMU ID=0x%x ON=%u VALID=%u ERR=%d ACC=%d,%d,%d GYR=%d,%d,%d AGE=%lu MAG=DISABLED\r\n", (unsigned)inertial.imu_id, (unsigned)inertial.imu_online, (unsigned)inertial.imu_valid, (int)inertial.imu_error, (int)inertial.acceleration[0], (int)inertial.acceleration[1], (int)inertial.acceleration[2], (int)inertial.gyroscope[0], (int)inertial.gyroscope[1], (int)inertial.gyroscope[2], (unsigned long)(now_ms - inertial.imu_ms));
#else
    int length = snprintf(
        message, sizeof(message),
        "IMU ID=0x%x ON=%u VALID=%u ERR=%d ACC=%d,%d,%d GYR=%d,%d,%d AGE=%lu MAG ID=0x%x ON=%u VALID=%u XYZ=%ld,%ld,%ld AGE=%lu ID_STAGE=%u I2C_ISR=0x%lx\r\n",
        (unsigned)inertial.imu_id, (unsigned)inertial.imu_online, (unsigned)inertial.imu_valid,
        (int)inertial.imu_error, (int)inertial.acceleration[0], (int)inertial.acceleration[1],
        (int)inertial.acceleration[2], (int)inertial.gyroscope[0], (int)inertial.gyroscope[1],
        (int)inertial.gyroscope[2], (unsigned long)(now_ms - inertial.imu_ms), (unsigned)inertial.mag_id,
        (unsigned)inertial.mag_online, (unsigned)inertial.mag_valid, (long)inertial.magnetic[0],
        (long)inertial.magnetic[1], (long)inertial.magnetic[2], (unsigned long)(now_ms - inertial.mag_ms),
        (unsigned)inertial.mag_id_read.stage, (unsigned long)inertial.mag_id_read.isr);
#endif
    if (length > 0 && (size_t)length < sizeof(message))
    {
      (void)debug_uart_write(message);
    }
  }
  else if (command == 'W')
  {
    const power_monitor_t power = power_sensors_snapshot();
    char message[224];
#if MOPBOT_BOARD_D
    int length = snprintf(message, sizeof(message), "POWER VIN=%lumV WHEEL I=%lu,%lumA PUMP I=INVALID RAW=%u,%u,%u VDDA=%lu LIMIT=%lu..%lumV/%lu,%lumA VALID=%u AGE=%lu FAULT=0x%lx\r\n", (unsigned long)power.battery_mv, (unsigned long)power.current_ma[0], (unsigned long)power.current_ma[1], (unsigned)power.raw[0], (unsigned)power.raw[1], (unsigned)power.raw[2], (unsigned long)power.limits.reference_mv, (unsigned long)power.limits.minimum_mv, (unsigned long)power.limits.maximum_mv, (unsigned long)power.limits.left_limit_ma, (unsigned long)power.limits.right_limit_ma, (unsigned)power.valid, (unsigned long)(now_ms - power.sample_ms), (unsigned long)power_sensors_faults(now_ms));
#else
    int length = snprintf(
        message, sizeof(message),
        "POWER BAT=%lumV I=%lu,%lu,%lumA RAW=%u,%u,%u,%u VDDA=%lu LIMIT=%lu..%lumV/%lu,%lu,%lumA VALID=%u AGE=%lu FAULT=0x%lx\r\n",
        (unsigned long)power.battery_mv, (unsigned long)power.current_ma[0],
        (unsigned long)power.current_ma[1], (unsigned long)power.current_ma[2], (unsigned)power.raw[0],
        (unsigned)power.raw[1], (unsigned)power.raw[2], (unsigned)power.raw[3],
        (unsigned long)power.limits.reference_mv, (unsigned long)power.limits.minimum_mv,
        (unsigned long)power.limits.maximum_mv, (unsigned long)power.limits.left_limit_ma,
        (unsigned long)power.limits.right_limit_ma, (unsigned long)power.limits.pump_limit_ma,
        (unsigned)power.valid, (unsigned long)(now_ms - power.sample_ms),
        (unsigned long)power_sensors_faults(now_ms));
#endif
    if (length > 0 && (size_t)length < sizeof(message))
    {
      (void)debug_uart_write(message);
    }
  }
  else if (command == 'O')
  {
    const wheel_odometry_snapshot_t pose = wheel_odometry_snapshot(now_ms);
    if (fabsf(pose.pose.x_m) > 10000.0f || fabsf(pose.pose.y_m) > 10000.0f)
    {
      (void)debug_uart_write("ODOM OUT OF DISPLAY RANGE\r\n");
      return;
    }
    char message[144];
    int length = snprintf(message, sizeof(message),
                          "ODOM CONFIG=%u VALID=%u X=%ldmm Y=%ldmm HEADING=%ldmrad AGE=%lu\r\n",
                          (unsigned)pose.configured, (unsigned)pose.valid, (long)(pose.pose.x_m * 1000.0f),
                          (long)(pose.pose.y_m * 1000.0f), (long)(pose.pose.heading_rad * 1000.0f),
                          (unsigned long)(now_ms - pose.sample_ms));
    if (length > 0 && (size_t)length < sizeof(message))
    {
      (void)debug_uart_write(message);
    }
  }
  else if (command == 'Z')
  {
    reply(wheel_odometry_reset(), "POSE ZEROED; WAIT FOR SAMPLES\r\n");
  }
  else if (command == 'F')
  {
    char message[160];
#if !BOARD_HAS_CLIFF_SENSORS
    int length = snprintf(message, sizeof(message), "READY ARMED=%u DRIVER=%u PROX=0x%lx CLIFF=DISABLED POWER=0x%lx BUTTON=%u FAULT=0x%lx DEMO=%u\r\n",
                          (unsigned)robot_control_is_armed(), (unsigned)motor_output_fault_active(),
                          (unsigned long)proximity_sensors_faults(now_ms), (unsigned long)power_sensors_faults(now_ms),
                          (unsigned)operator_input_stop_active(), (unsigned long)robot_control_snapshot().faults, (unsigned)robot_control_demo_active());
#else
    int length =
        snprintf(message, sizeof(message),
                 "READY ARMED=%u DRIVER=%u PROX=0x%lx CLIFF=0x%lx POWER=0x%lx BUTTON=%u FAULT=0x%lx\r\n",
                 (unsigned)robot_control_is_armed(), (unsigned)motor_output_fault_active(),
                 (unsigned long)proximity_sensors_faults(now_ms), (unsigned long)cliff_sensors_faults(now_ms),
                 (unsigned long)power_sensors_faults(now_ms), (unsigned)operator_input_stop_active(),
                 (unsigned long)robot_control_snapshot().faults);
#endif
    if (length > 0 && (size_t)length < sizeof(message))
    {
      (void)debug_uart_write(message);
    }
  }
  else if (command == 'H')
  {
    report_proximity(now_ms);
  }
  else if (command == 'I')
  {
    reply(proximity_sensors_retry(), "TOF INIT OK; WAIT FOR FRESH READINGS\r\n");
  }
  else if (command == 'T')
  {
    report_counts();
  }
  else if (command == 'V')
  {
    report_speed();
  }
  else if (command == 'Q')
  {
    report_robot_state();
  }
  else if (command == 'X')
  {
    reply(clear_robot_fault(now_ms), "FAULT CLEARED; IDLE\r\n");
  }
  else if (command == '?' && MOPBOT_BOARD_D)
  {
    (void)debug_uart_write("BOARD D J17 start/stop demo S stop A arm P both :P L% R% ms L/l left R/r right Q state F ready T counts H ToF I retry J cliff W power :E min max L R unused vdda N IMU Y retry X clear\r\n");
  }
  else if (command == '?')
  {
    (void)debug_uart_write(
        "A arm S stop :P L% R% ms :L rpm/:R rpm/:B L R :D Lsign Rsign :C kp_milli ki_milli Q state F ready T count V rpm H ToF I retry K cal J cliff W power :E min max L R P vdda :G dia track O pose Z zero :M v w U/u pump N IMU Y retry\r\n");
  }
}
