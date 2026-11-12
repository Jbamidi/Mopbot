#ifndef MOPBOT_PROXIMITY_SENSORS_H
#define MOPBOT_PROXIMITY_SENSORS_H
#include "proximity.h"
bool proximity_sensors_init(void);
bool proximity_sensors_retry(void);
void proximity_sensors_poll(uint32_t now_ms);
uint32_t proximity_sensors_faults(uint32_t now_ms);
proximity_t proximity_sensors_snapshot(void);
#endif
