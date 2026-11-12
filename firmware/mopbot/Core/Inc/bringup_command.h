#ifndef MOPBOT_BRINGUP_COMMAND_H
#define MOPBOT_BRINGUP_COMMAND_H
#include <stdbool.h>
#include <stdint.h>
bool bringup_parse_values(const char *text, char name, int32_t *values, uint32_t count);
#endif
