#ifndef MOPBOT_DIFFERENTIAL_DRIVE_H
#define MOPBOT_DIFFERENTIAL_DRIVE_H

#include <stdbool.h>

typedef struct
{
  float wheel_radius_m;
  float track_width_m;
  float max_wheel_rpm;
} drive_geometry_t;

typedef struct
{
  float left_rpm;
  float right_rpm;
  bool limited;
} drive_wheel_request_t;

typedef struct
{
  float linear_mps;
  float angular_radps;
} drive_body_velocity_t;

bool differential_drive_geometry_valid(const drive_geometry_t *geometry);
bool differential_drive_wheel_request(const drive_geometry_t *geometry, float linear_mps, float angular_radps, drive_wheel_request_t *request);
bool differential_drive_body_velocity(const drive_geometry_t *geometry, float left_rpm, float right_rpm, drive_body_velocity_t *velocity);

#endif
