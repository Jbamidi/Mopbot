#include "board_profile.h"
#include "robot_control.h"
#include "proximity_sensors.h"
#include "cliff_sensors.h"
#include "watchdog.h"
#include "power_sensors.h"
#include "operator_input.h"
#include "pump_controller.h"
#include "wheel_encoders.h"
#include "usart.h"

#define DEMO_BACKUP_MS 3500U
#define DEMO_TURN_DISTANCE_MARGIN_MM 50U
#define DEMO_PATH_CLEAR_MS 150U
#define DEMO_DIRECTION_SETTLE_MS 150U
#define DEMO_RECOVERY_TURN_MS 400U
#define DEMO_ENCODER_MAX_AGE_MS 150U
#define DEMO_ENCODER_RAMP_SETTLE_MS 250U
#define DEMO_ENCODER_TIMEOUT_MS 650U

static robot_state_t robot;
static pump_controller_t pump;

typedef enum
{
  DEMO_OFF,
  DEMO_WAITING,
  DEMO_WAKING,
  DEMO_MOVING
} demo_phase_t;

typedef enum
{
  DEMO_NO_MOTION,
  DEMO_FORWARD,
  DEMO_LEFT,
  DEMO_RIGHT,
  DEMO_REVERSE
} demo_motion_t;

static const struct
{
  int32_t left;
  int32_t right;
} demo_pwm[] = {
    [DEMO_FORWARD] = {20, 20},
    [DEMO_LEFT] = {16, -16},
    [DEMO_RIGHT] = {-16, 16},
    [DEMO_REVERSE] = {-16, -16},
};

static demo_phase_t demo_phase;
static demo_motion_t demo_motion;
static demo_motion_t preferred_turn;
static demo_motion_t demo_recovery_turn;
static uint32_t demo_phase_ms;
static uint32_t demo_feedback_ms;
static uint32_t demo_clear_ms;
static bool demo_path_clearing;

bool robot_control_demo_active(void)
{
  return demo_phase != DEMO_OFF;
}

bool robot_control_demo_reversing(void)
{
  return robot_control_demo_active() && demo_motion == DEMO_REVERSE;
}

static pump_feedback_t pump_feedback(void)
{
  const wheel_encoder_snapshot_t encoders = wheel_encoders_snapshot();
  const pump_feedback_t feedback = {
      .left_rpm = encoders.left.rpm,
      .right_rpm = encoders.right.rpm,
      .sample_ms = encoders.sample_ms,
      .valid = encoders.left_status == ENCODER_OK && encoders.right_status == ENCODER_OK && encoders.left.elapsed_ms > 0U && encoders.left.elapsed_ms <= 150U && encoders.left.elapsed_ms == encoders.right.elapsed_ms};
  return feedback;
}

void robot_control_init(void)
{
  demo_phase = DEMO_OFF;
  motor_output_stop();
  robot_state_init(&robot);
  pump_controller_stop(&pump);
  if (watchdog_was_reset())
  {
    robot_control_trip_fault(ROBOT_FAULT_WATCHDOG);
  }
}

void robot_control_stop(void)
{
  demo_phase = DEMO_OFF;
  motor_output_stop();
  robot_state_stop(&robot);
  pump_controller_stop(&pump);
}

void robot_control_trip_fault(robot_fault_t fault)
{
  demo_phase = DEMO_OFF;
  motor_output_stop();
  (void)robot_state_trip_fault(&robot, (uint32_t)fault);
  pump_controller_stop(&pump);
}

static demo_motion_t choose_demo_motion(const proximity_t *sensors, uint32_t faults)
{
  if ((faults & ROBOT_FAULT_OBSTACLE) == 0U)
  {
    return DEMO_FORWARD;
  }
  const proximity_range_t *left = &sensors->ranges[TOF_LEFT];
  const proximity_range_t *right = &sensors->ranges[TOF_RIGHT];
  if (left->blocked && !right->blocked)
  {
    return DEMO_RIGHT;
  }
  if (right->blocked && !left->blocked)
  {
    return DEMO_LEFT;
  }
  if (left->blocked && right->blocked && left->range_status == 0U && right->range_status == 0U && left->distance_mm > 0U && right->distance_mm > 0U)
  {
    if ((uint32_t)left->distance_mm + DEMO_TURN_DISTANCE_MARGIN_MM < right->distance_mm)
    {
      return DEMO_RIGHT;
    }
    if ((uint32_t)right->distance_mm + DEMO_TURN_DISTANCE_MARGIN_MM < left->distance_mm)
    {
      return DEMO_LEFT;
    }
  }
  return preferred_turn;
}

static void demo_wait(uint32_t now_ms)
{
  motor_output_stop();
  robot_state_stop(&robot);
  demo_phase = DEMO_WAITING;
  demo_motion = DEMO_NO_MOTION;
  demo_phase_ms = now_ms;
}

static void demo_check_motion(uint32_t now_ms)
{
  const wheel_encoder_snapshot_t wheels = wheel_encoders_snapshot();
  const uint32_t sample_age_ms = now_ms - wheels.sample_ms;
  const bool left_reverse = demo_pwm[demo_motion].left < 0;
  const bool right_reverse = demo_pwm[demo_motion].right < 0;
  const bool left_moving = wheels.left.delta_counts != 0 && (wheels.left.delta_counts < 0) == left_reverse;
  const bool right_moving = wheels.right.delta_counts != 0 && (wheels.right.delta_counts < 0) == right_reverse;
  const bool sample_fresh = sample_age_ms <= DEMO_ENCODER_MAX_AGE_MS;
  const bool sample_after_ramp = (uint32_t)(now_ms - demo_phase_ms) >= sample_age_ms + DEMO_ENCODER_RAMP_SETTLE_MS;
  const bool encoders_ok = wheels.left_status == ENCODER_OK && wheels.right_status == ENCODER_OK;
  const bool moving = sample_fresh && sample_after_ramp && encoders_ok && left_moving && right_moving;
  if (moving)
  {
    demo_feedback_ms = wheels.sample_ms;
    if (demo_motion == DEMO_FORWARD && !motor_output_set_pump(50U, now_ms))
    {
      robot_control_trip_fault(ROBOT_FAULT_CONTROL);
    }
  }
  else
  {
    (void)motor_output_set_pump(0U, now_ms);
    if ((uint32_t)(now_ms - demo_feedback_ms) >= DEMO_ENCODER_TIMEOUT_MS)
    {
      robot_control_trip_fault(ROBOT_FAULT_ENCODER);
    }
  }
}

static void demo_poll(uint32_t now_ms, uint32_t faults)
{
  uint32_t safety_faults = faults & ~(uint32_t)(ROBOT_FAULT_OBSTACLE | ROBOT_FAULT_BUMPER);
  if (motor_output_fault_active())
  {
    safety_faults |= ROBOT_FAULT_DRIVER;
  }
  if (safety_faults != 0U)
  {
    robot_control_trip_fault((robot_fault_t)safety_faults);
    return;
  }
  const proximity_t sensors = proximity_sensors_snapshot();
  const bool bumper_pressed = (faults & ROBOT_FAULT_BUMPER) != 0U;
  if (bumper_pressed && demo_motion != DEMO_REVERSE)
  {
    demo_recovery_turn = preferred_turn;
    if (sensors.bumper_pressed[0] && !sensors.bumper_pressed[1])
    {
      demo_recovery_turn = DEMO_RIGHT;
    }
    else if (sensors.bumper_pressed[1] && !sensors.bumper_pressed[0])
    {
      demo_recovery_turn = DEMO_LEFT;
    }
    demo_wait(now_ms);
    demo_motion = DEMO_REVERSE;
    (void)debug_uart_write("BUMPER HIT; BACKING UP\r\n");
    return;
  }
  if (demo_phase == DEMO_MOVING)
  {
    if (demo_motion == DEMO_FORWARD && (faults & ROBOT_FAULT_OBSTACLE) != 0U)
    {
      demo_wait(now_ms);
      return;
    }
    const uint32_t motion_ms = now_ms - demo_phase_ms;
    if (demo_motion == DEMO_REVERSE && motion_ms >= DEMO_BACKUP_MS)
    {
      if (bumper_pressed)
      {
        robot_control_trip_fault(ROBOT_FAULT_BUMPER);
      }
      else
      {
        demo_wait(now_ms);
      }
      return;
    }
    if (demo_motion == DEMO_LEFT || demo_motion == DEMO_RIGHT)
    {
      const bool turn_complete = demo_recovery_turn == DEMO_NO_MOTION || motion_ms >= DEMO_RECOVERY_TURN_MS;
      if ((faults & ROBOT_FAULT_OBSTACLE) != 0U)
      {
        demo_path_clearing = false;
      }
      else if (!demo_path_clearing)
      {
        demo_path_clearing = true;
        demo_clear_ms = now_ms;
      }
      else if ((uint32_t)(now_ms - demo_clear_ms) >= DEMO_PATH_CLEAR_MS && turn_complete)
      {
        demo_recovery_turn = DEMO_NO_MOTION;
        demo_wait(now_ms);
        return;
      }
    }
    if (!motor_output_refresh_pair(now_ms))
    {
      robot_control_trip_fault(ROBOT_FAULT_CONTROL);
      return;
    }
    demo_check_motion(now_ms);
    return;
  }

  demo_motion_t next = choose_demo_motion(&sensors, faults);
  if (demo_motion == DEMO_REVERSE)
  {
    next = DEMO_REVERSE;
  }
  else if (demo_recovery_turn != DEMO_NO_MOTION)
  {
    next = demo_recovery_turn;
  }
  if (demo_phase == DEMO_WAITING)
  {
    if (next != demo_motion)
    {
      demo_motion = next;
      demo_phase_ms = now_ms;
    }
    if ((uint32_t)(now_ms - demo_phase_ms) < DEMO_DIRECTION_SETTLE_MS)
    {
      return;
    }
    if (!motor_output_arm(now_ms))
    {
      robot_control_trip_fault(ROBOT_FAULT_CONTROL);
      return;
    }
    demo_phase = DEMO_WAKING;
    demo_phase_ms = now_ms;
    return;
  }

  if (next != demo_motion)
  {
    demo_wait(now_ms);
    return;
  }
  if ((uint32_t)(now_ms - demo_phase_ms) < MOTOR_DRIVER_WAKE_MS)
  {
    return;
  }
  if (!motor_output_run_pair(demo_pwm[next].left, demo_pwm[next].right, MOTOR_PAIR_COMMAND_TIMEOUT_MS, now_ms) || !robot_state_transition(&robot, ROBOT_DRIVING))
  {
    robot_control_trip_fault(ROBOT_FAULT_CONTROL);
    return;
  }
  demo_phase = DEMO_MOVING;
  demo_phase_ms = now_ms;
  demo_feedback_ms = now_ms;
  demo_path_clearing = false;
  if (next == DEMO_LEFT)
  {
    (void)debug_uart_write("DEMO PIVOT LEFT\r\n");
  }
  else if (next == DEMO_RIGHT)
  {
    (void)debug_uart_write("DEMO PIVOT RIGHT\r\n");
  }
}

bool robot_control_start_demo(uint32_t now_ms)
{
  if (!MOPBOT_BOARD_D || robot_control_demo_active() || robot.mode != ROBOT_IDLE || robot.faults != 0U || motor_output_is_armed() || operator_input_stop_active())
  {
    return false;
  }
  const uint32_t faults = proximity_sensors_faults(now_ms) | cliff_sensors_faults(now_ms) | power_sensors_faults(now_ms);
  if ((faults & ~(uint32_t)ROBOT_FAULT_OBSTACLE) != 0U)
  {
    return false;
  }
  if (preferred_turn == DEMO_LEFT)
  {
    preferred_turn = DEMO_RIGHT;
  }
  else
  {
    preferred_turn = DEMO_LEFT;
  }
  demo_recovery_turn = DEMO_NO_MOTION;
  demo_wait(now_ms);
  const proximity_t sensors = proximity_sensors_snapshot();
  demo_motion = choose_demo_motion(&sensors, faults);
  return true;
}

void robot_control_poll(uint32_t now_ms)
{
  if (operator_input_stop_active())
  {
    robot_control_stop();
    return;
  }
  const uint32_t sensor_faults =
      (proximity_sensors_faults(now_ms) | cliff_sensors_faults(now_ms) | power_sensors_faults(now_ms));
  if (robot_control_demo_active())
  {
    demo_poll(now_ms, sensor_faults);
    return;
  }
  if ((sensor_faults & ROBOT_FAULT_BUMPER) != 0U || ((motor_output_is_armed() || robot_state_motion_allowed(&robot)) && sensor_faults != 0U))
  {
    robot_control_trip_fault((robot_fault_t)sensor_faults);
    return;
  }
  if (motor_output_fault_active())
  {
    robot_control_trip_fault(ROBOT_FAULT_DRIVER);
    return;
  }
  motor_output_poll(now_ms);
  if (robot.mode == ROBOT_FAULT)
  {
    motor_output_stop();
    pump_controller_stop(&pump);
    return;
  }
  if (robot_state_motion_allowed(&robot) && !motor_output_is_armed())
  {
    robot_control_stop();
    return;
  }
  if (pump.active)
  {
    const pump_feedback_t feedback = pump_feedback();
    const uint32_t percent =
        pump_controller_update(&pump, &robot, motor_output_is_armed(), &feedback, now_ms);
    if (percent == 0U)
    {
      robot_control_stop_pump(now_ms);
    }
    else if (!motor_output_set_pump(percent, now_ms))
    {
      robot_control_stop_pump(now_ms);
    }
  }
}

bool robot_control_arm(uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (robot_control_demo_active() || robot.mode != ROBOT_IDLE || robot.faults != 0U || operator_input_stop_active())
  {
    return false;
  }
  const uint32_t sensor_faults =
      (proximity_sensors_faults(now_ms) | cliff_sensors_faults(now_ms) | power_sensors_faults(now_ms));
  if (sensor_faults != 0U)
  {
    robot_control_trip_fault((robot_fault_t)sensor_faults);
    return false;
  }
  return motor_output_arm(now_ms);
}

bool robot_control_begin_test(motor_side_t side, int32_t signed_percent, uint32_t duration_ms, uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (robot_control_demo_active() || robot.mode != ROBOT_IDLE || robot.faults != 0U)
  {
    return false;
  }
  if (!motor_output_run(side, signed_percent, duration_ms, now_ms))
  {
    if (motor_output_fault_active())
    {
      robot_control_trip_fault(ROBOT_FAULT_DRIVER);
    }
    return false;
  }
  if (!robot_state_transition(&robot, ROBOT_DRIVING))
  {
    robot_control_trip_fault(ROBOT_FAULT_CONTROL);
    return false;
  }
  return true;
}

bool robot_control_request_speed(motor_side_t side, float target_rpm)
{
  if (side == MOTOR_LEFT)
  {
    return robot_state_request_wheels(&robot, target_rpm, 0.0f);
  }
  else if (side == MOTOR_RIGHT)
  {
    return robot_state_request_wheels(&robot, 0.0f, target_rpm);
  }
  else
  {
    return false;
  }
}

bool robot_control_request_drive_speed(float left_rpm, float right_rpm)
{
  return robot_state_request_wheels(&robot, left_rpm, right_rpm);
}

bool robot_control_set_percent(int32_t signed_percent, uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (!robot_state_motion_allowed(&robot))
  {
    return false;
  }
  if (!motor_output_set_percent(signed_percent, now_ms))
  {
    robot_control_trip_fault(ROBOT_FAULT_CONTROL);
    return false;
  }
  return true;
}

bool robot_control_begin_drive_test(int32_t left_percent, int32_t right_percent, uint32_t duration_ms, uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (robot_control_demo_active() || robot.mode != ROBOT_IDLE || robot.faults != 0U)
  {
    return false;
  }
  if (!motor_output_run_pair(left_percent, right_percent, duration_ms, now_ms))
  {
    if (motor_output_fault_active())
    {
      robot_control_trip_fault(ROBOT_FAULT_DRIVER);
    }
    return false;
  }
  if (!robot_state_transition(&robot, ROBOT_DRIVING))
  {
    robot_control_trip_fault(ROBOT_FAULT_CONTROL);
    return false;
  }
  return true;
}

bool robot_control_set_drive_percent(int32_t left_percent, int32_t right_percent, uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (!robot_state_motion_allowed(&robot))
  {
    return false;
  }
  if (!motor_output_set_pair(left_percent, right_percent, now_ms))
  {
    robot_control_trip_fault(ROBOT_FAULT_CONTROL);
    return false;
  }
  return true;
}

void robot_control_stop_pump(uint32_t now_ms)
{
  (void)motor_output_set_pump(0U, now_ms);
  pump_controller_stop(&pump);
  if (robot.mode == ROBOT_CLEANING)
  {
    (void)robot_state_transition(&robot, ROBOT_DRIVING);
  }
}

bool robot_control_begin_pump_test(uint32_t percent, uint32_t duration_ms, uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (MOPBOT_BOARD_D || pump.active || robot.mode != ROBOT_DRIVING || !robot_control_is_armed())
  {
    return false;
  }
  const pump_feedback_t feedback = pump_feedback();
  if (!robot_state_transition(&robot, ROBOT_CLEANING) || !robot_state_request_cleaning(&robot, true))
  {
    return false;
  }
  if (!pump_controller_start(&pump, &robot, true, &feedback, percent, duration_ms, now_ms))
  {
    robot_control_stop_pump(now_ms);
    return false;
  }
  if (!motor_output_set_pump(percent, now_ms))
  {
    robot_control_stop_pump(now_ms);
    return false;
  }
  return true;
}

bool robot_control_clear_fault(bool software_sources_clear, uint32_t now_ms)
{
  robot_control_poll(now_ms);
  if (motor_output_is_armed() || motor_output_fault_active() || (proximity_sensors_faults(now_ms) | cliff_sensors_faults(now_ms) | power_sensors_faults(now_ms)) != 0U)
  {
    return false;
  }
  return robot_state_clear_fault(&robot, software_sources_clear);
}

bool robot_control_is_armed(void)
{
  return robot.mode != ROBOT_FAULT && robot.faults == 0U && motor_output_is_armed();
}

robot_state_t robot_control_snapshot(void)
{
  return robot;
}
