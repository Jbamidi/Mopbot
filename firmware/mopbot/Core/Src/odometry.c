#include "odometry.h"
#include <math.h>
#include <stddef.h>

static const float pi = 3.141592653589793f;
static const float two_pi = 6.283185307179586f;

static float normalize_heading(float heading_rad)
{
  float heading = fmodf(heading_rad, two_pi);
  if (heading >= pi)
  {
    heading -= two_pi;
  }
  else if (heading < -pi)
  {
    heading += two_pi;
  }
  return heading;
}

bool odometry_init(odometry_t *odometry, const drive_geometry_t *geometry, uint32_t left_counts_per_revolution, uint32_t right_counts_per_revolution)
{
  if (odometry == NULL)
  {
    return false;
  }
  drive_geometry_t configuration = {0};
  if (geometry != NULL)
  {
    configuration = *geometry;
  }
  *odometry = (odometry_t){0};
  if (!differential_drive_geometry_valid(&configuration) || left_counts_per_revolution == 0U || right_counts_per_revolution == 0U)
  {
    return false;
  }
  odometry->geometry = configuration;
  odometry->left_counts_per_revolution = left_counts_per_revolution;
  odometry->right_counts_per_revolution = right_counts_per_revolution;
  odometry->configured = true;
  odometry->valid = true;
  return true;
}

bool odometry_reset(odometry_t *odometry, float x_m, float y_m, float heading_rad)
{
  if (odometry == NULL || !odometry->configured || !differential_drive_geometry_valid(&odometry->geometry) || odometry->left_counts_per_revolution == 0U || odometry->right_counts_per_revolution == 0U || !isfinite(x_m) || !isfinite(y_m) || !isfinite(heading_rad))
  {
    return false;
  }
  odometry->pose = (odometry_pose_t){.x_m = x_m, .y_m = y_m, .heading_rad = normalize_heading(heading_rad)};
  odometry->valid = true;
  return true;
}

bool odometry_update(odometry_t *odometry, int32_t left_delta_counts, int32_t right_delta_counts)
{
  if (odometry == NULL || !odometry->configured || !odometry->valid)
  {
    return false;
  }
  if (!differential_drive_geometry_valid(&odometry->geometry) || odometry->left_counts_per_revolution == 0U || odometry->right_counts_per_revolution == 0U)
  {
    odometry->valid = false;
    return false;
  }
  const float circumference = two_pi * odometry->geometry.wheel_radius_m;
  const float left_m =
      ((float)left_delta_counts / (float)odometry->left_counts_per_revolution) * circumference;
  const float right_m =
      ((float)right_delta_counts / (float)odometry->right_counts_per_revolution) * circumference;
  const float distance_m = left_m * 0.5f + right_m * 0.5f;
  const float delta_heading = (right_m - left_m) / odometry->geometry.track_width_m;
  if (!isfinite(circumference) || !isfinite(distance_m) || !isfinite(delta_heading))
  {
    odometry->valid = false;
    return false;
  }
  const float half_angle = delta_heading * 0.5f;
  float arc_scale;
  if (fabsf(half_angle) < 0.001f)
  {
    arc_scale = 1.0f - half_angle * half_angle / 6.0f;
  }
  else
  {
    arc_scale = sinf(half_angle) / half_angle;
  }
  const float midpoint_heading = odometry->pose.heading_rad + half_angle;
  const float chord_m = distance_m * arc_scale;
  odometry_pose_t next = {.x_m = odometry->pose.x_m + chord_m * cosf(midpoint_heading),
                          .y_m = odometry->pose.y_m + chord_m * sinf(midpoint_heading),
                          .heading_rad = normalize_heading(odometry->pose.heading_rad + delta_heading)};
  if (!isfinite(next.x_m) || !isfinite(next.y_m) || !isfinite(next.heading_rad))
  {
    odometry->valid = false;
    return false;
  }
  odometry->pose = next;
  return true;
}

void odometry_invalidate(odometry_t *odometry)
{
  if (odometry == NULL)
  {
    return;
  }
  odometry->valid = false;
}

bool odometry_snapshot(const odometry_t *odometry, odometry_pose_t *pose)
{
  if (pose == NULL)
  {
    return false;
  }
  *pose = (odometry_pose_t){0};
  if (odometry == NULL || !odometry->configured || !odometry->valid)
  {
    return false;
  }
  if (!isfinite(odometry->pose.x_m) || !isfinite(odometry->pose.y_m) || !isfinite(odometry->pose.heading_rad))
  {
    return false;
  }
  *pose = odometry->pose;
  return true;
}
