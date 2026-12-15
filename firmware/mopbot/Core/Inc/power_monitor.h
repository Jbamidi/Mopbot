#ifndef MOPBOT_POWER_MONITOR_H
#define MOPBOT_POWER_MONITOR_H
#include <stdbool.h>
#include <stdint.h>

enum
{
  POWER_ADC_VIN,
  POWER_ADC_LEFT,
  POWER_ADC_RIGHT,
  POWER_ADC_PUMP,
  POWER_ADC_COUNT
};

enum
{
  POWER_CURRENT_LEFT,
  POWER_CURRENT_RIGHT,
  POWER_CURRENT_PUMP,
  POWER_CURRENT_COUNT
};

typedef struct
{
  uint32_t minimum_mv;
  uint32_t maximum_mv;
  uint32_t left_limit_ma;
  uint32_t right_limit_ma;
  uint32_t pump_limit_ma;
  uint32_t reference_mv;
} power_limits_t;
typedef struct
{
  power_limits_t limits;
  uint16_t raw[POWER_ADC_COUNT];
  uint32_t battery_mv;
  uint32_t current_ma[POWER_CURRENT_COUNT];
  uint32_t sample_ms;
  bool valid;
} power_monitor_t;
void power_monitor_init(power_monitor_t *monitor);
bool power_monitor_configure(power_monitor_t *monitor, const power_limits_t *limits);
void power_monitor_update(power_monitor_t *monitor, const uint16_t raw[POWER_ADC_COUNT], bool valid, uint32_t now_ms);
uint32_t power_monitor_faults(const power_monitor_t *monitor, uint32_t now_ms);
#endif
