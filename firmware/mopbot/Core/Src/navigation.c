#include "navigation.h"
#include <math.h>
#include <stddef.h>

static const float pi = 3.141592653589793f;
static const float two_pi = 6.283185307179586f;

static bool configuration_valid(const navigation_config_t *config)
{
  if (config == NULL)
  {
    return false;
  }
  if (!isfinite(config->max_linear_mps) || !isfinite(config->max_angular_radps) || !isfinite(config->distance_gain) || !isfinite(config->heading_gain) || !isfinite(config->position_tolerance_m) || !isfinite(config->alignment_tolerance_rad) || !isfinite(config->realign_threshold_rad))
  {
    return false;
  }
  return config->max_linear_mps > 0.0f && config->max_angular_radps > 0.0f && config->distance_gain > 0.0f && config->heading_gain > 0.0f && config->position_tolerance_m > 0.0f && config->alignment_tolerance_rad > 0.0f && config->realign_threshold_rad > config->alignment_tolerance_rad && config->realign_threshold_rad <= pi * 0.5f && config->goal_timeout_ms > 0U && config->goal_timeout_ms <= INT32_MAX && config->max_update_gap_ms > 0U && config->max_update_gap_ms <= config->goal_timeout_ms;
}

static navigation_status_t finish(navigation_t *navigation, navigation_status_t status)
{
  navigation->goal = (navigation_goal_t){0};
  navigation->started_ms = 0U;
  navigation->last_update_ms = 0U;
  navigation->status = status;
  return status;
}

bool navigation_init(navigation_t *navigation, const navigation_config_t *config)
{
  if (navigation == NULL)
  {
    return false;
  }
  navigation_config_t configuration = {0};
  if (config != NULL)
  {
    configuration = *config;
  }
  *navigation = (navigation_t){.status = NAVIGATION_INVALID_CONFIG};
  if (!configuration_valid(&configuration))
  {
    return false;
  }
  navigation->config = configuration;
  navigation->status = NAVIGATION_IDLE;
  navigation->configured = true;
  return true;
}

bool navigation_is_active(const navigation_t *navigation)
{
  return navigation != NULL && (navigation->status == NAVIGATION_TURNING || navigation->status == NAVIGATION_DRIVING);
}

bool navigation_start(navigation_t *navigation, float goal_x_m, float goal_y_m, uint32_t now_ms)
{
  if (navigation == NULL || !navigation->configured || !configuration_valid(&navigation->config) || navigation_is_active(navigation) || !isfinite(goal_x_m) || !isfinite(goal_y_m))
  {
    return false;
  }
  navigation->goal = (navigation_goal_t){.x_m = goal_x_m, .y_m = goal_y_m};
  navigation->started_ms = now_ms;
  navigation->last_update_ms = now_ms;
  navigation->status = NAVIGATION_TURNING;
  return true;
}

void navigation_cancel(navigation_t *navigation)
{
  if (navigation == NULL)
  {
    return;
  }
  (void)finish(navigation, NAVIGATION_CANCELLED);
}

navigation_status_t navigation_update(navigation_t *navigation, const navigation_feedback_t *feedback, bool motion_allowed, uint32_t now_ms, drive_body_velocity_t *velocity)
{
  if (navigation == NULL)
  {
    if (velocity != NULL)
    {
      *velocity = (drive_body_velocity_t){0};
    }
    return NAVIGATION_INVALID_CONFIG;
  }
  if (velocity == NULL)
  {
    return finish(navigation, NAVIGATION_INVALID_CONFIG);
  }
  *velocity = (drive_body_velocity_t){0};
  if (!navigation->configured || !configuration_valid(&navigation->config))
  {
    return finish(navigation, NAVIGATION_INVALID_CONFIG);
  }
  if (!navigation_is_active(navigation))
  {
    return navigation->status;
  }
  if (!motion_allowed)
  {
    return finish(navigation, NAVIGATION_CANCELLED);
  }
  if (feedback == NULL || !feedback->valid || !isfinite(feedback->pose.x_m) || !isfinite(feedback->pose.y_m) || !isfinite(feedback->pose.heading_rad))
  {
    return finish(navigation, NAVIGATION_INVALID_POSE);
  }
  if ((uint32_t)(now_ms - navigation->started_ms) >= navigation->config.goal_timeout_ms)
  {
    return finish(navigation, NAVIGATION_TIMED_OUT);
  }
  if ((uint32_t)(now_ms - navigation->last_update_ms) > navigation->config.max_update_gap_ms)
  {
    return finish(navigation, NAVIGATION_UPDATE_TIMEOUT);
  }
  if ((uint32_t)(now_ms - feedback->sample_ms) > navigation->config.max_update_gap_ms)
  {
    return finish(navigation, NAVIGATION_STALE_POSE);
  }
  const float dx = navigation->goal.x_m - feedback->pose.x_m;
  const float dy = navigation->goal.y_m - feedback->pose.y_m;
  const float distance = hypotf(dx, dy);
  if (!isfinite(distance))
  {
    return finish(navigation, NAVIGATION_INVALID_POSE);
  }
  if (distance <= navigation->config.position_tolerance_m)
  {
    return finish(navigation, NAVIGATION_COMPLETE);
  }
  const float heading = fmodf(feedback->pose.heading_rad, two_pi);
  float heading_error = atan2f(dy, dx) - heading;
  if (heading_error >= pi)
  {
    heading_error -= two_pi;
  }
  else if (heading_error < -pi)
  {
    heading_error += two_pi;
  }
  if (navigation->status == NAVIGATION_TURNING && fabsf(heading_error) <= navigation->config.alignment_tolerance_rad)
  {
    navigation->status = NAVIGATION_DRIVING;
  }
  else if (navigation->status == NAVIGATION_DRIVING && fabsf(heading_error) >= navigation->config.realign_threshold_rad)
  {
    navigation->status = NAVIGATION_TURNING;
  }
  float angular = navigation->config.heading_gain * heading_error;
  if (angular > navigation->config.max_angular_radps)
  {
    angular = navigation->config.max_angular_radps;
  }
  else if (angular < -navigation->config.max_angular_radps)
  {
    angular = -navigation->config.max_angular_radps;
  }
  float linear = 0.0f;
  if (navigation->status == NAVIGATION_DRIVING)
  {
    linear = navigation->config.distance_gain * distance;
    if (linear > navigation->config.max_linear_mps)
    {
      linear = navigation->config.max_linear_mps;
    }
    linear *= cosf(heading_error);
  }
  if (!isfinite(linear) || !isfinite(angular))
  {
    return finish(navigation, NAVIGATION_INVALID_POSE);
  }
  *velocity = (drive_body_velocity_t){.linear_mps = linear, .angular_radps = angular};
  navigation->last_update_ms = now_ms;
  return navigation->status;
}

navigation_status_t navigation_request_motion(navigation_t *navigation, robot_state_t *robot, const drive_geometry_t *geometry, const navigation_feedback_t *feedback, uint32_t now_ms)
{
  const bool was_active = navigation_is_active(navigation);
  drive_body_velocity_t velocity;
  navigation_status_t status =
      navigation_update(navigation, feedback, robot_state_motion_allowed(robot), now_ms, &velocity);
  if (!was_active)
  {
    return status;
  }
  if (status == NAVIGATION_INVALID_POSE || status == NAVIGATION_STALE_POSE)
  {
    (void)robot_state_trip_fault(robot, ROBOT_FAULT_ENCODER);
    return status;
  }
  if (status == NAVIGATION_UPDATE_TIMEOUT || status == NAVIGATION_INVALID_CONFIG)
  {
    (void)robot_state_trip_fault(robot, ROBOT_FAULT_CONTROL);
    return status;
  }
  if (!navigation_is_active(navigation))
  {
    robot_state_stop(robot);
    return status;
  }
  drive_wheel_request_t applied;
  if (!robot_state_request_motion(robot, geometry, velocity.linear_mps, velocity.angular_radps, &applied))
  {
    navigation_cancel(navigation);
    (void)robot_state_trip_fault(robot, ROBOT_FAULT_CONTROL);
    return NAVIGATION_CANCELLED;
  }
  return status;
}

const char *navigation_status_name(navigation_status_t status)
{
  if (status == NAVIGATION_IDLE)
  {
    return "IDLE";
  }
  else if (status == NAVIGATION_TURNING)
  {
    return "TURNING";
  }
  else if (status == NAVIGATION_DRIVING)
  {
    return "DRIVING";
  }
  else if (status == NAVIGATION_COMPLETE)
  {
    return "COMPLETE";
  }
  else if (status == NAVIGATION_CANCELLED)
  {
    return "CANCELLED";
  }
  else if (status == NAVIGATION_TIMED_OUT)
  {
    return "TIMED_OUT";
  }
  else if (status == NAVIGATION_INVALID_POSE)
  {
    return "INVALID_POSE";
  }
  else if (status == NAVIGATION_STALE_POSE)
  {
    return "STALE_POSE";
  }
  else if (status == NAVIGATION_UPDATE_TIMEOUT)
  {
    return "UPDATE_TIMEOUT";
  }
  else if (status == NAVIGATION_INVALID_CONFIG)
  {
    return "INVALID_CONFIG";
  }
  else
  {
    return "INVALID";
  }
}
