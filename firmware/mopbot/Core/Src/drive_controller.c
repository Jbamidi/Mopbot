#include "drive_controller.h"
#include <math.h>
#include <stddef.h>

bool drive_controller_init(drive_controller_t *controller, float kp, float ki, float max_percent)
{
  if (controller == NULL)
  {
    return false;
  }
  *controller = (drive_controller_t){0};
  if (!isfinite(max_percent) || max_percent > 30.0f)
  {
    return false;
  }
  if (!speed_controller_init(&controller->left, kp, ki, max_percent) || !speed_controller_init(&controller->right, kp, ki, max_percent))
  {
    return false;
  }
  controller->configured = true;
  return true;
}

void drive_controller_reset(drive_controller_t *controller)
{
  if (controller == NULL)
  {
    return;
  }
  speed_controller_reset(&controller->left);
  speed_controller_reset(&controller->right);
  controller->previous_sample_ms = 0U;
  controller->has_sample = false;
}

static bool fail(drive_controller_t *controller, robot_state_t *robot, robot_fault_t fault)
{
  drive_controller_reset(controller);
  (void)robot_state_trip_fault(robot, (uint32_t)fault);
  return false;
}

static bool direction_changed(const speed_controller_t *controller, float target_rpm)
{
  return (controller->direction > 0 && target_rpm < 0.0f) || (controller->direction < 0 && target_rpm > 0.0f);
}

bool drive_controller_update(drive_controller_t *controller, robot_state_t *robot, const drive_feedback_t *feedback, uint32_t now_ms, drive_output_t *output)
{
  if (output == NULL)
  {
    return fail(controller, robot, ROBOT_FAULT_CONTROL);
  }
  *output = (drive_output_t){0};
  if (controller == NULL || !controller->configured || robot == NULL)
  {
    return fail(controller, robot, ROBOT_FAULT_CONTROL);
  }
  if (!robot_state_motion_allowed(robot))
  {
    drive_controller_reset(controller);
    return true;
  }
  if (!isfinite(robot->left_rpm) || !isfinite(robot->right_rpm) || fabsf(robot->left_rpm) > ROBOT_MAX_REQUEST_RPM || fabsf(robot->right_rpm) > ROBOT_MAX_REQUEST_RPM)
  {
    return fail(controller, robot, ROBOT_FAULT_CONTROL);
  }
  if (controller->left.max_percent > 30.0f || controller->right.max_percent > 30.0f)
  {
    return fail(controller, robot, ROBOT_FAULT_CONTROL);
  }
  if (feedback == NULL || !feedback->valid || !isfinite(feedback->left_rpm) || !isfinite(feedback->right_rpm) || feedback->elapsed_ms == 0U || feedback->elapsed_ms > 250U || (uint32_t)(now_ms - feedback->sample_ms) > 250U)
  {
    return fail(controller, robot, ROBOT_FAULT_ENCODER);
  }
  if (controller->has_sample && (uint32_t)(feedback->sample_ms - controller->previous_sample_ms) != feedback->elapsed_ms)
  {
    return fail(controller, robot, ROBOT_FAULT_ENCODER);
  }
  if (direction_changed(&controller->left, robot->left_rpm) || direction_changed(&controller->right, robot->right_rpm))
  {
    return fail(controller, robot, ROBOT_FAULT_CONTROL);
  }
  speed_controller_t left = controller->left;
  speed_controller_t right = controller->right;
  drive_output_t candidate = {0};
  if (!speed_controller_update(&left, robot->left_rpm, feedback->left_rpm, feedback->elapsed_ms, &candidate.left_percent) || !speed_controller_update(&right, robot->right_rpm, feedback->right_rpm, feedback->elapsed_ms, &candidate.right_percent))
  {
    return fail(controller, robot, ROBOT_FAULT_CONTROL);
  }
  controller->left = left;
  controller->right = right;
  controller->previous_sample_ms = feedback->sample_ms;
  controller->has_sample = true;
  candidate.enabled = robot->left_rpm != 0.0f || robot->right_rpm != 0.0f;
  *output = candidate;
  return true;
}
