#ifndef MOPBOT_MOTOR_TEST_H
#define MOPBOT_MOTOR_TEST_H

#include <stdint.h>

void motor_test_poll(uint32_t now_ms);
void motor_test_update_speed(uint32_t now_ms);

#endif
