#ifndef MOPBOT_BOARD_ADC_H
#define MOPBOT_BOARD_ADC_H
#include <stdbool.h>
#include <stdint.h>
bool board_adc_init(void);
bool board_adc_read(uint32_t channel, uint16_t *value);
#endif
