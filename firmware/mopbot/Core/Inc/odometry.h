#ifndef MOPBOT_ODOMETRY_H
#define MOPBOT_ODOMETRY_H

#include "differential_drive.h"
#include <stdint.h>

typedef struct
{
  float x_m;
  float y_m;
  float heading_rad;
} odometry_pose_t;

typedef struct
{
  drive_geometry_t geometry;
  uint32_t left_counts_per_revolution;
  uint32_t right_counts_per_revolution;
  odometry_pose_t pose;
  bool configured;
  bool valid;
} odometry_t;

bool odometry_init(odometry_t *odometry, const drive_geometry_t *geometry, uint32_t left_counts_per_revolution, uint32_t right_counts_per_revolution);
bool odometry_reset(odometry_t *odometry, float x_m, float y_m, float heading_rad);
bool odometry_update(odometry_t *odometry, int32_t left_delta_counts, int32_t right_delta_counts);
void odometry_invalidate(odometry_t *odometry);
bool odometry_snapshot(const odometry_t *odometry, odometry_pose_t *pose);

#endif
