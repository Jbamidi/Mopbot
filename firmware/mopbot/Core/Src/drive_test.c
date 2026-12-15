#include "drive_test.h"
#include "drive_controller.h"
#include "robot_control.h"
#include <math.h>
#include <stddef.h>

static drive_controller_t controller;
static bool active;
static float configured_kp = 1.0f;
static float configured_ki = 0.5f;
static uint32_t started_ms;
static uint32_t last_update_ms;

static bool feedback_valid(const wheel_encoder_snapshot_t *feedback, uint32_t now_ms)
{
  if (feedback == NULL || feedback->left_status != ENCODER_OK || feedback->right_status != ENCODER_OK)
  {
    return false;
  }
  const uint32_t elapsed_ms = feedback->left.elapsed_ms;
  const bool interval_valid = elapsed_ms > 0U && elapsed_ms <= 250U && elapsed_ms == feedback->right.elapsed_ms;
  const bool sample_fresh = (uint32_t)(now_ms - feedback->sample_ms) <= 250U;
  return interval_valid && sample_fresh && isfinite(feedback->left.rpm) && isfinite(feedback->right.rpm);
}

void drive_test_cancel(void)
{
  if (active)
  {
    robot_control_stop();
  }
  active = false;
  started_ms = 0U;
  last_update_ms = 0U;
  drive_controller_reset(&controller);
}

static void fail_test(robot_fault_t fault)
{
  robot_control_trip_fault(fault);
  drive_test_cancel();
}

bool drive_test_is_active(void)
{
  return active;
}

bool drive_test_configure_gains(float kp, float ki)
{
  if (active || robot_control_is_armed() || !isfinite(kp) || !isfinite(ki) || kp <= 0.0f || kp > 10.0f || ki < 0.0f || ki > 10.0f)
  {
    return false;
  }
  configured_kp = kp;
  configured_ki = ki;
  return true;
}

bool drive_test_start(float left_rpm, float right_rpm, uint32_t duration_ms, const wheel_encoder_snapshot_t *feedback, uint32_t now_ms)
{
  if (active || duration_ms == 0U || duration_ms > 1000U)
  {
    return false;
  }
  const bool speed_valid = isfinite(left_rpm) && isfinite(right_rpm) && fabsf(left_rpm) <= ROBOT_MAX_REQUEST_RPM && fabsf(right_rpm) <= ROBOT_MAX_REQUEST_RPM;
  if (!speed_valid || (left_rpm == 0.0f && right_rpm == 0.0f) || !feedback_valid(feedback, now_ms))
  {
    return false;
  }
  if (!drive_controller_init(&controller, configured_kp, configured_ki, 30.0f))
  {
    return false;
  }
  if (!robot_control_begin_drive_test(0, 0, duration_ms, now_ms))
  {
    return false;
  }
  if (!robot_control_request_drive_speed(left_rpm, right_rpm))
  {
    fail_test(ROBOT_FAULT_CONTROL);
    return false;
  }
  started_ms = now_ms;
  last_update_ms = now_ms;
  active = true;
  return true;
}

void drive_test_poll(uint32_t now_ms)
{
  if (!active)
  {
    return;
  }
  robot_control_poll(now_ms);
  const robot_state_t robot = robot_control_snapshot();
  if (!robot_state_motion_allowed(&robot) || !robot_control_is_armed())
  {
    drive_test_cancel();
    return;
  }
  if ((uint32_t)(now_ms - last_update_ms) > 250U)
  {
    fail_test(ROBOT_FAULT_ENCODER);
  }
}

static int32_t rounded_percent(float percent)
{
  if (percent >= 0.0f)
  {
    return (int32_t)(percent + 0.5f);
  }
  return (int32_t)(percent - 0.5f);
}

void drive_test_update(const wheel_encoder_snapshot_t *feedback, uint32_t now_ms)
{
  drive_test_poll(now_ms);
  if (!active)
  {
    return;
  }
  if (!feedback_valid(feedback, now_ms))
  {
    fail_test(ROBOT_FAULT_ENCODER);
    return;
  }
  const uint32_t sample_offset_ms = feedback->sample_ms - started_ms;
  if (sample_offset_ms > INT32_MAX || sample_offset_ms < feedback->left.elapsed_ms)
  {
    return;
  }
  robot_state_t robot = robot_control_snapshot();
  const bool left_reversed = (robot.left_rpm > 0.0f && feedback->left.rpm < -1.0f) || (robot.left_rpm < 0.0f && feedback->left.rpm > 1.0f);
  const bool right_reversed = (robot.right_rpm > 0.0f && feedback->right.rpm < -1.0f) || (robot.right_rpm < 0.0f && feedback->right.rpm > 1.0f);
  if (left_reversed || right_reversed)
  {
    fail_test(ROBOT_FAULT_ENCODER);
    return;
  }
  const drive_feedback_t measurement = {.left_rpm = feedback->left.rpm,
                                        .right_rpm = feedback->right.rpm,
                                        .sample_ms = feedback->sample_ms,
                                        .elapsed_ms = feedback->left.elapsed_ms,
                                        .valid = true};
  drive_output_t output;
  if (!drive_controller_update(&controller, &robot, &measurement, now_ms, &output))
  {
    if ((robot.faults & ROBOT_FAULT_ENCODER) != 0U)
    {
      fail_test(ROBOT_FAULT_ENCODER);
    }
    else
    {
      fail_test(ROBOT_FAULT_CONTROL);
    }
    return;
  }
  if (!output.enabled)
  {
    robot_control_stop();
    drive_test_cancel();
    return;
  }
  if (!robot_control_set_drive_percent(rounded_percent(output.left_percent), rounded_percent(output.right_percent), now_ms))
  {
    fail_test(ROBOT_FAULT_CONTROL);
    return;
  }
  last_update_ms = feedback->sample_ms;
}
