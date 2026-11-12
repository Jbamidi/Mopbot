#ifndef MOPBOT_DRIVE_TEST_H
#define MOPBOT_DRIVE_TEST_H

#include "wheel_encoders.h"

bool drive_test_start(float left_rpm, float right_rpm, uint32_t duration_ms, const wheel_encoder_snapshot_t *feedback, uint32_t now_ms);
void drive_test_update(const wheel_encoder_snapshot_t *feedback, uint32_t now_ms);
void drive_test_poll(uint32_t now_ms);
void drive_test_cancel(void);
bool drive_test_is_active(void);
bool drive_test_configure_gains(float kp, float ki);

#endif
