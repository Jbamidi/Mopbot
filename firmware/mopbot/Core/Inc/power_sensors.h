#ifndef MOPBOT_POWER_SENSORS_H
#define MOPBOT_POWER_SENSORS_H
#include "power_monitor.h"
bool power_sensors_init(void);
void power_sensors_poll(uint32_t now_ms);
bool power_sensors_configure(const power_limits_t *limits);
uint32_t power_sensors_faults(uint32_t now_ms);
power_monitor_t power_sensors_snapshot(void);
#endif
