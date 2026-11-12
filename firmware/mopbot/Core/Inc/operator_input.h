#ifndef MOPBOT_OPERATOR_INPUT_H
#define MOPBOT_OPERATOR_INPUT_H
#include <stdbool.h>
#include <stdint.h>
void operator_input_init(void);
void operator_input_poll(uint32_t now_ms);
bool operator_input_stop_active(void);
#endif
