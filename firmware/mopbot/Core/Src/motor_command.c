#include "motor_command.h"
#include <stddef.h>

bool motor_speed_command_parse(const char *text, motor_speed_command_t *command)
{
  if (text == NULL || command == NULL)
  {
    return false;
  }
  motor_speed_command_t parsed = {0};
  if (text[0] == 'L')
  {
    parsed.side = MOTOR_LEFT;
  }
  else if (text[0] == 'R')
  {
    parsed.side = MOTOR_RIGHT;
  }
  else
  {
    return false;
  }
  if (text[1] != ' ')
  {
    return false;
  }
  const char *cursor = text + 2;
  while (*cursor == ' ')
  {
    cursor++;
  }
  if (*cursor < '0' || *cursor > '9')
  {
    return false;
  }
  while (*cursor >= '0' && *cursor <= '9')
  {
    parsed.target_rpm = parsed.target_rpm * 10U + (uint32_t)(*cursor - '0');
    if (parsed.target_rpm > MOTOR_SPEED_TEST_MAX_RPM)
    {
      return false;
    }
    cursor++;
  }
  while (*cursor == ' ')
  {
    cursor++;
  }
  if (*cursor != '\0' || parsed.target_rpm == 0U)
  {
    return false;
  }
  *command = parsed;
  return true;
}

static bool parse_signed_rpm(const char **cursor, int32_t *rpm)
{
  int32_t sign = 1;
  if (**cursor == '-')
  {
    sign = -1;
    (*cursor)++;
  }
  else if (**cursor == '+')
  {
    (*cursor)++;
  }
  if (**cursor < '0' || **cursor > '9')
  {
    return false;
  }
  uint32_t magnitude = 0U;
  while (**cursor >= '0' && **cursor <= '9')
  {
    magnitude = magnitude * 10U + (uint32_t)(**cursor - '0');
    if (magnitude > MOTOR_SPEED_TEST_MAX_RPM)
    {
      return false;
    }
    (*cursor)++;
  }
  *rpm = (int32_t)magnitude * sign;
  return true;
}

bool motor_drive_command_parse(const char *text, motor_drive_command_t *command)
{
  if (text == NULL || command == NULL || text[0] != 'B' || text[1] != ' ')
  {
    return false;
  }
  motor_drive_command_t parsed = {0};
  const char *cursor = text + 2;
  while (*cursor == ' ')
  {
    cursor++;
  }
  if (!parse_signed_rpm(&cursor, &parsed.left_rpm) || *cursor != ' ')
  {
    return false;
  }
  while (*cursor == ' ')
  {
    cursor++;
  }
  if (!parse_signed_rpm(&cursor, &parsed.right_rpm))
  {
    return false;
  }
  while (*cursor == ' ')
  {
    cursor++;
  }
  if (*cursor != '\0' || (parsed.left_rpm == 0 && parsed.right_rpm == 0))
  {
    return false;
  }
  *command = parsed;
  return true;
}
