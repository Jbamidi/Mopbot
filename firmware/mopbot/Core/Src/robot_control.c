#include "board_profile.h"
#include "robot_control.h"
#include "proximity_sensors.h"
#include "cliff_sensors.h"
#include "watchdog.h"
#include "power_sensors.h"
#include "operator_input.h"
#include "pump_controller.h"
#include "wheel_encoders.h"

static robot_state_t robot;
static pump_controller_t pump;

static pump_feedback_t pump_feedback(void)
{
  const wheel_encoder_snapshot_t encoders = wheel_encoders_snapshot();
  const pump_feedback_t feedback = {
      .left_rpm = encoders.left.rpm,
      .right_rpm = encoders.right.rpm,
      .sample_ms = encoders.sample_ms,
      .valid = encoders.left_status == ENCODER_OK && encoders.right_status == ENCODER_OK &&
               encoders.left.elapsed_ms > 0U && encoders.left.elapsed_ms <= 150U &&
               encoders.left.elapsed_ms == encoders.right.elapsed_ms};
  return feedback;
}

void robot_control_init(void)
{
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
  motor_output_stop();
  robot_state_stop(&robot);
  pump_controller_stop(&pump);
}

void robot_control_trip_fault(robot_fault_t fault)
{
  motor_output_stop();
  (void)robot_state_trip_fault(&robot, (uint32_t)fault);
  pump_controller_stop(&pump);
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
  if (robot.mode != ROBOT_IDLE || robot.faults != 0U || operator_input_stop_active())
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
  if (robot.mode != ROBOT_IDLE || robot.faults != 0U)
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
  if (robot.mode != ROBOT_IDLE || robot.faults != 0U)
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
