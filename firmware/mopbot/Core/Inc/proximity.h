#ifndef MOPBOT_PROXIMITY_H
#define MOPBOT_PROXIMITY_H

#include <stdbool.h>
#include <stdint.h>
#include "board_profile.h"

#if MOPBOT_BOARD_D
#define PROXIMITY_STOP_MM 450U
#define PROXIMITY_CLEAR_MM 1000U
#define PROXIMITY_MAX_AGE_MS 500U
#else
#define PROXIMITY_STOP_MM 200U
#define PROXIMITY_CLEAR_MM 250U
#define PROXIMITY_MAX_AGE_MS 250U
#endif
#define BUMPER_RELEASE_MS 20U

enum
{
  TOF_LEFT,
  TOF_CENTER,
  TOF_RIGHT,
  TOF_COUNT
};

typedef struct
{
  uint16_t distance_mm;
  uint8_t range_status;
  uint32_t sample_ms;
  bool valid;
  bool blocked;
  bool no_target;
} proximity_range_t;

typedef struct
{
  bool bumper_pressed[2];
  bool bumper_releasing[2];
  uint32_t release_since_ms[2];
  proximity_range_t ranges[TOF_COUNT];
} proximity_t;

void proximity_init(proximity_t *state);
void proximity_update_bumpers(proximity_t *state, bool left_pressed, bool right_pressed, uint32_t now_ms);
void proximity_update_range(proximity_t *state, uint32_t sensor, uint16_t distance_mm, uint8_t range_status, bool valid, uint32_t now_ms);
void proximity_update_vl53(proximity_t *state, uint32_t sensor, uint16_t raw_mm, uint8_t raw_status, uint16_t distance_mm, uint8_t range_status, uint32_t signal_rate, uint32_t now_ms);
uint32_t proximity_faults(const proximity_t *state, uint32_t now_ms);

#endif
