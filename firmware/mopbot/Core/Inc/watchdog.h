#ifndef MOPBOT_WATCHDOG_H
#define MOPBOT_WATCHDOG_H

#include <stdbool.h>

void watchdog_capture_reset(void);
bool watchdog_was_reset(void);
bool watchdog_start(void);
void watchdog_refresh(void);
bool watchdog_begin_maintenance(void);
void watchdog_service_maintenance(void);
void watchdog_end_maintenance(void);

#endif
