#ifndef MOPBOT_CLIFF_H
#define MOPBOT_CLIFF_H
#include <stdbool.h>
#include <stdint.h>
#define CLIFF_MAX_AGE_MS 100U
#define CLIFF_CALIBRATION_SAMPLES 16U
#define CLIFF_MIN_CONTRAST 200U
typedef struct
{
  uint16_t off[2];
  uint16_t on[2];
  uint16_t contrast[2];
  uint16_t baseline[2];
  uint16_t minimum[2];
  uint16_t maximum[2];
  uint32_t sum[2];
  uint32_t sample_ms;
  uint32_t calibration_ms;
  uint8_t samples;
  bool valid;
  bool calibrated;
  bool calibrating;
  bool detected[2];
} cliff_t;
void cliff_init(cliff_t *sensor);
void cliff_begin_calibration(cliff_t *sensor, uint32_t now_ms);
void cliff_update(cliff_t *sensor, const uint16_t off[2], const uint16_t on[2], bool valid, uint32_t now_ms);
uint32_t cliff_faults(const cliff_t *sensor, uint32_t now_ms);
#endif
