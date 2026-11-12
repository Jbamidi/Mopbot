#ifndef MOPBOT_CLIFF_SENSORS_H
#define MOPBOT_CLIFF_SENSORS_H
#include "cliff.h"
bool cliff_sensors_init(void);
bool cliff_sensors_calibrate(uint32_t now_ms);
void cliff_sensors_poll(uint32_t now_ms);
uint32_t cliff_sensors_faults(uint32_t now_ms);
cliff_t cliff_sensors_snapshot(void);
#endif
