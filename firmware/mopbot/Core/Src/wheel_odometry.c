#include "wheel_odometry.h"
#include "board_config.h"
#include "motor_output.h"
#include <stddef.h>
static odometry_t state;
static uint32_t sample_ms;
static bool has_sample;
bool wheel_odometry_configure(uint32_t diameter_mm, uint32_t track_mm)
{
  if (motor_output_is_armed() || diameter_mm < 20U || diameter_mm > 300U || track_mm < 50U || track_mm > 1000U)
  {
    return false;
  }
  const drive_geometry_t geometry = {.wheel_radius_m = (float)diameter_mm / 2000.0f,
                                     .track_width_m = (float)track_mm / 1000.0f,
                                     .max_wheel_rpm = 30.0f};
  has_sample = false;
  return odometry_init(&state, &geometry, board_left_encoder.counts_per_wheel_revolution,
                       board_right_encoder.counts_per_wheel_revolution);
}
bool wheel_odometry_reset(void)
{
  if (motor_output_is_armed())
  {
    return false;
  }
  has_sample = false;
  return odometry_reset(&state, 0.0f, 0.0f, 0.0f);
}
void wheel_odometry_update(const wheel_encoder_snapshot_t *feedback, uint32_t now_ms)
{
  if (!state.configured || feedback == NULL)
  {
    return;
  }
  if (feedback->left_status == ENCODER_FIRST_SAMPLE || feedback->right_status == ENCODER_FIRST_SAMPLE)
  {
    has_sample = false;
    return;
  }
  const bool encoders_ok = feedback->left_status == ENCODER_OK && feedback->right_status == ENCODER_OK;
  const uint32_t elapsed_ms = feedback->left.elapsed_ms;
  const bool interval_valid = elapsed_ms > 0U && elapsed_ms <= 250U && elapsed_ms == feedback->right.elapsed_ms;
  const bool sample_fresh = (uint32_t)(now_ms - feedback->sample_ms) <= 250U;
  if (!encoders_ok || !interval_valid || !sample_fresh)
  {
    odometry_invalidate(&state);
    return;
  }
  if (!has_sample)
  {
    sample_ms = feedback->sample_ms;
    has_sample = true;
    return;
  }
  if (feedback->sample_ms == sample_ms)
  {
    return;
  }
  if ((uint32_t)(feedback->sample_ms - sample_ms) != elapsed_ms)
  {
    odometry_invalidate(&state);
    return;
  }
  sample_ms = feedback->sample_ms;
  (void)odometry_update(&state, feedback->left.delta_counts, feedback->right.delta_counts);
}
wheel_odometry_snapshot_t wheel_odometry_snapshot(uint32_t now_ms)
{
  wheel_odometry_snapshot_t snapshot = {
      .geometry = state.geometry, .sample_ms = sample_ms, .configured = state.configured};
  snapshot.valid =
      has_sample && (uint32_t)(now_ms - sample_ms) <= 250U && odometry_snapshot(&state, &snapshot.pose);
  return snapshot;
}
