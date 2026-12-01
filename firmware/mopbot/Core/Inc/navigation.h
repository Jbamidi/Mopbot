#ifndef MOPBOT_NAVIGATION_H
#define MOPBOT_NAVIGATION_H

#include "odometry.h"
#include "robot_state.h"

typedef enum
{
  NAVIGATION_IDLE,
  NAVIGATION_TURNING,
  NAVIGATION_DRIVING,
  NAVIGATION_COMPLETE,
  NAVIGATION_CANCELLED,
  NAVIGATION_TIMED_OUT,
  NAVIGATION_INVALID_POSE,
  NAVIGATION_STALE_POSE,
  NAVIGATION_UPDATE_TIMEOUT,
  NAVIGATION_INVALID_CONFIG
} navigation_status_t;

typedef struct
{
  float max_linear_mps;
  float max_angular_radps;
  float distance_gain;
  float heading_gain;
  float position_tolerance_m;
  float alignment_tolerance_rad;
  float realign_threshold_rad;
  uint32_t goal_timeout_ms;
  uint32_t max_update_gap_ms;
} navigation_config_t;

typedef struct
{
  float x_m;
  float y_m;
} navigation_goal_t;

typedef struct
{
  odometry_pose_t pose;
  uint32_t sample_ms;
  bool valid;
} navigation_feedback_t;

typedef struct
{
  navigation_config_t config;
  navigation_goal_t goal;
  navigation_status_t status;
  uint32_t started_ms;
  uint32_t last_update_ms;
  bool configured;
} navigation_t;

bool navigation_init(navigation_t *navigation, const navigation_config_t *config);
bool navigation_start(navigation_t *navigation, float goal_x_m, float goal_y_m, uint32_t now_ms);
void navigation_cancel(navigation_t *navigation);
bool navigation_is_active(const navigation_t *navigation);
navigation_status_t navigation_update(navigation_t *navigation, const navigation_feedback_t *feedback, bool motion_allowed, uint32_t now_ms, drive_body_velocity_t *velocity);
navigation_status_t navigation_request_motion(navigation_t *navigation, robot_state_t *robot, const drive_geometry_t *geometry, const navigation_feedback_t *feedback, uint32_t now_ms);
const char *navigation_status_name(navigation_status_t status);

#endif
