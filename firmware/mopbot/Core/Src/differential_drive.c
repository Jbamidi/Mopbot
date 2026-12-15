#include "differential_drive.h"
#include <math.h>
#include <stddef.h>

static const float two_pi = 6.283185307179586f;

bool differential_drive_geometry_valid(const drive_geometry_t *geometry)
{
  if (geometry == NULL)
  {
    return false;
  }
  const float radius = geometry->wheel_radius_m;
  const float track_width = geometry->track_width_m;
  const float max_rpm = geometry->max_wheel_rpm;
  if (!isfinite(radius) || radius <= 0.0f || !isfinite(two_pi * radius))
  {
    return false;
  }
  if (!isfinite(track_width) || track_width * 0.5f <= 0.0f)
  {
    return false;
  }
  return isfinite(max_rpm) && max_rpm > 0.0f;
}

bool differential_drive_wheel_request(const drive_geometry_t *geometry, float linear_mps, float angular_radps, drive_wheel_request_t *request)
{
  if (request == NULL)
  {
    return false;
  }
  *request = (drive_wheel_request_t){0};
  if (!differential_drive_geometry_valid(geometry) || !isfinite(linear_mps) || !isfinite(angular_radps))
  {
    return false;
  }
  const float circumference = two_pi * geometry->wheel_radius_m;
  const float turn_mps = angular_radps * (geometry->track_width_m * 0.5f);
  if (!isfinite(circumference) || circumference <= 0.0f || !isfinite(turn_mps))
  {
    return false;
  }
  float left_rpm = ((linear_mps - turn_mps) / circumference) * 60.0f;
  float right_rpm = ((linear_mps + turn_mps) / circumference) * 60.0f;
  if (!isfinite(left_rpm) || !isfinite(right_rpm))
  {
    return false;
  }
  const float left_speed = fabsf(left_rpm);
  const float right_speed = fabsf(right_rpm);
  float peak = left_speed;
  if (right_speed > peak)
  {
    peak = right_speed;
  }
  bool limited = false;
  if (peak > geometry->max_wheel_rpm)
  {
    const float scale = geometry->max_wheel_rpm / peak;
    left_rpm *= scale;
    right_rpm *= scale;
    if (left_rpm > geometry->max_wheel_rpm)
    {
      left_rpm = geometry->max_wheel_rpm;
    }
    else if (left_rpm < -geometry->max_wheel_rpm)
    {
      left_rpm = -geometry->max_wheel_rpm;
    }
    if (right_rpm > geometry->max_wheel_rpm)
    {
      right_rpm = geometry->max_wheel_rpm;
    }
    else if (right_rpm < -geometry->max_wheel_rpm)
    {
      right_rpm = -geometry->max_wheel_rpm;
    }
    limited = true;
  }
  *request = (drive_wheel_request_t){.left_rpm = left_rpm, .right_rpm = right_rpm, .limited = limited};
  return true;
}

bool differential_drive_body_velocity(const drive_geometry_t *geometry, float left_rpm, float right_rpm, drive_body_velocity_t *velocity)
{
  if (velocity == NULL)
  {
    return false;
  }
  *velocity = (drive_body_velocity_t){0};
  if (!differential_drive_geometry_valid(geometry) || !isfinite(left_rpm) || !isfinite(right_rpm))
  {
    return false;
  }
  const float circumference = two_pi * geometry->wheel_radius_m;
  if (!isfinite(circumference) || circumference <= 0.0f)
  {
    return false;
  }
  const float left_mps = (left_rpm / 60.0f) * circumference;
  const float right_mps = (right_rpm / 60.0f) * circumference;
  const float linear_mps = left_mps * 0.5f + right_mps * 0.5f;
  const float angular_radps = (right_mps - left_mps) / geometry->track_width_m;
  if (!isfinite(linear_mps) || !isfinite(angular_radps))
  {
    return false;
  }
  *velocity = (drive_body_velocity_t){.linear_mps = linear_mps, .angular_radps = angular_radps};
  return true;
}
