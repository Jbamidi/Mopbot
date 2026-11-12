#ifndef MOPBOT_WHEEL_ODOMETRY_H
#define MOPBOT_WHEEL_ODOMETRY_H
#include "odometry.h"
#include "wheel_encoders.h"
typedef struct
{
  odometry_pose_t pose;
  drive_geometry_t geometry;
  uint32_t sample_ms;
  bool configured;
  bool valid;
} wheel_odometry_snapshot_t;
bool wheel_odometry_configure(uint32_t diameter_mm, uint32_t track_mm);
bool wheel_odometry_reset(void);
void wheel_odometry_update(const wheel_encoder_snapshot_t *feedback, uint32_t now_ms);
wheel_odometry_snapshot_t wheel_odometry_snapshot(uint32_t now_ms);
#endif
