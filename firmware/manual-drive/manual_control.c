#include "manual_control.h"

static void stop(manual_control_t *control, uint32_t now_ms)
{
    if (control->phase != MANUAL_OFF)
    {
        control->stopped_ms = now_ms;
    }
    control->phase = MANUAL_OFF;
    control->left = 0;
    control->right = 0;
}

void manual_control_init(manual_control_t *control, uint32_t now_ms)
{
    *control = (manual_control_t){0};
    control->stopped_ms = now_ms;
}

void manual_control_trip(manual_control_t *control, uint32_t now_ms)
{
    stop(control, now_ms);
    if (control->ready && !control->recovering)
    {
        control->recovering = true;
        control->interrupted_direction = control->requested;
        control->recovery_ms = now_ms;
    }
    control->requested = 0;
}

char manual_command_lowercase(char command)
{
    if (command >= 'A' && command <= 'Z')
    {
        return (char)(command + ('a' - 'A'));
    }
    return command;
}

bool manual_command_is_direction(char command)
{
    return command == 'w' || command == 'a' || command == 's' || command == 'd';
}

void manual_control_command(manual_control_t *control, char command, bool blocked, uint32_t now_ms)
{
    command = manual_command_lowercase(command);
    if (command == ' ' || command == 'x')
    {
        stop(control, now_ms);
        control->requested = 0;
        control->ready = false;
        if (!blocked && control->released && (uint32_t)(now_ms - control->released_ms) >= MANUAL_RELEASE_MS)
        {
            control->ready = true;
            control->recovering = false;
        }
        return;
    }
    if (!manual_command_is_direction(command))
    {
        manual_control_trip(control, now_ms);
        return;
    }
    if (control->recovering)
    {
        const bool quiet = (uint32_t)(now_ms - control->recovery_ms) >= MANUAL_RECOVERY_QUIET_MS;
        control->recovery_ms = now_ms;
        if (blocked || !control->released || (uint32_t)(now_ms - control->released_ms) < MANUAL_RELEASE_MS || !quiet || command == control->interrupted_direction)
        {
            return;
        }
        control->recovering = false;
    }
    if (!control->ready || blocked)
    {
        return;
    }
    if (command != control->requested)
    {
        stop(control, now_ms);
    }
    control->requested = command;
}

void manual_control_update(manual_control_t *control, bool blocked, bool driver_fault, uint32_t now_ms)
{
    if (blocked)
    {
        control->released = false;
        manual_control_trip(control, now_ms);
        return;
    }
    if (!control->released)
    {
        control->released = true;
        control->released_ms = now_ms;
    }
    if (!control->ready || control->recovering || control->requested == 0)
    {
        return;
    }
    if (control->phase == MANUAL_OFF)
    {
        if ((uint32_t)(now_ms - control->stopped_ms) >= MANUAL_DIRECTION_PAUSE_MS)
        {
            control->phase = MANUAL_WAKING;
            control->wake_ms = now_ms;
        }
        return;
    }
    if (control->phase == MANUAL_WAKING && (uint32_t)(now_ms - control->wake_ms) < MANUAL_DRIVER_WAKE_MS)
    {
        return;
    }
    if (driver_fault)
    {
        manual_control_trip(control, now_ms);
        return;
    }
    control->phase = MANUAL_RUNNING;
    if (control->requested == 'w')
    {
        control->left = 1;
        control->right = 1;
    }
    else if (control->requested == 's')
    {
        control->left = -1;
        control->right = -1;
    }
    else if (control->requested == 'a')
    {
        control->left = -1;
        control->right = 1;
    }
    else
    {
        control->left = 1;
        control->right = -1;
    }
}
