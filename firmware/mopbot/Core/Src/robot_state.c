#include "robot_state.h"
#include <math.h>
#include <stddef.h>

static void clear_requests(robot_state_t *robot)
{
  robot->left_rpm = 0.0f;
  robot->right_rpm = 0.0f;
  robot->cleaning_requested = false;
}

void robot_state_init(robot_state_t *robot)
{
  if (robot == NULL)
  {
    return;
  }
  *robot = (robot_state_t){.mode = ROBOT_IDLE};
}

bool robot_state_motion_allowed(const robot_state_t *robot)
{
  return robot != NULL && robot->faults == 0U && (robot->mode == ROBOT_DRIVING || robot->mode == ROBOT_CLEANING);
}

bool robot_state_cleaning_allowed(const robot_state_t *robot)
{
  return robot != NULL && robot->faults == 0U && robot->mode == ROBOT_CLEANING;
}

void robot_state_stop(robot_state_t *robot)
{
  if (robot == NULL)
  {
    return;
  }
  clear_requests(robot);
  if (robot->mode != ROBOT_FAULT && robot->faults == 0U)
  {
    robot->mode = ROBOT_IDLE;
  }
  else
  {
    robot->mode = ROBOT_FAULT;
  }
}

bool robot_state_transition(robot_state_t *robot, robot_mode_t next_mode)
{
  if (robot == NULL || robot->mode < ROBOT_IDLE || robot->mode > ROBOT_FAULT || robot->mode == ROBOT_FAULT || robot->faults != 0U)
  {
    return false;
  }
  if (next_mode == ROBOT_IDLE)
  {
    robot_state_stop(robot);
    return true;
  }
  if (next_mode == ROBOT_DRIVING)
  {
    robot->mode = ROBOT_DRIVING;
    robot->cleaning_requested = false;
    return true;
  }
  if (next_mode == ROBOT_CLEANING && (robot->mode == ROBOT_DRIVING || robot->mode == ROBOT_CLEANING))
  {
    robot->mode = ROBOT_CLEANING;
    return true;
  }
  return false;
}

bool robot_state_request_wheels(robot_state_t *robot, float left_rpm, float right_rpm)
{
  if (!robot_state_motion_allowed(robot) || !isfinite(left_rpm) || !isfinite(right_rpm) || left_rpm < -ROBOT_MAX_REQUEST_RPM || left_rpm > ROBOT_MAX_REQUEST_RPM || right_rpm < -ROBOT_MAX_REQUEST_RPM || right_rpm > ROBOT_MAX_REQUEST_RPM)
  {
    return false;
  }
  robot->left_rpm = left_rpm;
  robot->right_rpm = right_rpm;
  return true;
}

bool robot_state_request_motion(robot_state_t *robot, const drive_geometry_t *geometry, float linear_mps, float angular_radps, drive_wheel_request_t *applied)
{
  if (applied == NULL)
  {
    return false;
  }
  *applied = (drive_wheel_request_t){0};
  if (!robot_state_motion_allowed(robot) || !differential_drive_geometry_valid(geometry))
  {
    return false;
  }
  drive_geometry_t effective_geometry = *geometry;
  if (effective_geometry.max_wheel_rpm > ROBOT_MAX_REQUEST_RPM)
  {
    effective_geometry.max_wheel_rpm = ROBOT_MAX_REQUEST_RPM;
  }
  drive_wheel_request_t request;
  if (!differential_drive_wheel_request(&effective_geometry, linear_mps, angular_radps, &request) || !robot_state_request_wheels(robot, request.left_rpm, request.right_rpm))
  {
    return false;
  }
  *applied = request;
  return true;
}

bool robot_state_request_cleaning(robot_state_t *robot, bool enabled)
{
  if (!robot_state_cleaning_allowed(robot))
  {
    return false;
  }
  robot->cleaning_requested = enabled;
  return true;
}

bool robot_state_trip_fault(robot_state_t *robot, uint32_t faults)
{
  const uint32_t valid_faults = ROBOT_FAULT_DRIVER | ROBOT_FAULT_ENCODER | ROBOT_FAULT_UART |
                                ROBOT_FAULT_CONTROL | ROBOT_FAULT_INITIALIZATION | ROBOT_FAULT_BUMPER |
                                ROBOT_FAULT_OBSTACLE | ROBOT_FAULT_SENSOR | ROBOT_FAULT_WATCHDOG |
                                ROBOT_FAULT_CLIFF | ROBOT_FAULT_POWER;
  if (robot == NULL || faults == 0U || (faults & ~valid_faults) != 0U)
  {
    return false;
  }
  clear_requests(robot);
  robot->faults |= faults;
  robot->mode = ROBOT_FAULT;
  return true;
}

bool robot_state_clear_fault(robot_state_t *robot, bool sources_clear)
{
  if (robot == NULL || robot->mode != ROBOT_FAULT || !sources_clear)
  {
    return false;
  }
  robot_state_init(robot);
  return true;
}

const char *robot_state_mode_name(robot_mode_t mode)
{
  if (mode == ROBOT_IDLE)
  {
    return "IDLE";
  }
  else if (mode == ROBOT_DRIVING)
  {
    return "DRIVING";
  }
  else if (mode == ROBOT_CLEANING)
  {
    return "CLEANING";
  }
  else if (mode == ROBOT_FAULT)
  {
    return "FAULT";
  }
  else
  {
    return "INVALID";
  }
}
