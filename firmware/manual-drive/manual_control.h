#ifndef MOPBOT_MANUAL_CONTROL_H
#define MOPBOT_MANUAL_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#define MANUAL_DIRECTION_PAUSE_MS 250U
#define MANUAL_DRIVER_WAKE_MS 5U
#define MANUAL_RELEASE_MS 20U
#define MANUAL_RECOVERY_QUIET_MS 500U

typedef enum
{
    MANUAL_OFF,
    MANUAL_WAKING,
    MANUAL_RUNNING
} manual_phase_t;

typedef struct
{
    manual_phase_t phase;
    bool ready;
    bool released;
    bool recovering;
    uint32_t released_ms;
    uint32_t stopped_ms;
    uint32_t wake_ms;
    uint32_t recovery_ms;
    char requested;
    char interrupted_direction;
    int32_t left;
    int32_t right;
} manual_control_t;

char manual_command_lowercase(char command);
bool manual_command_is_direction(char command);
void manual_control_init(manual_control_t *control, uint32_t now_ms);
void manual_control_trip(manual_control_t *control, uint32_t now_ms);
void manual_control_command(manual_control_t *control, char command, bool blocked, uint32_t now_ms);
void manual_control_update(manual_control_t *control, bool blocked, bool driver_fault, uint32_t now_ms);

#endif
