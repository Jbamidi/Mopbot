#include "bringup_command.h"
#include <stddef.h>
bool bringup_parse_values(const char *text, char name, int32_t *values, uint32_t count)
{
  if (text == NULL || values == NULL || count == 0U || count > 6U || text[0] != name || text[1] != ' ')
  {
    return false;
  }
  const char *cursor = text + 2;
  int32_t parsed[6] = {0};
  for (uint32_t i = 0U; i < count; ++i)
  {
    while (*cursor == ' ')
    {
      ++cursor;
    }
    int32_t sign = 1;
    if (*cursor == '-')
    {
      sign = -1;
      ++cursor;
    }
    else if (*cursor == '+')
    {
      ++cursor;
    }
    if (*cursor < '0' || *cursor > '9')
    {
      return false;
    }
    uint32_t value = 0U;
    while (*cursor >= '0' && *cursor <= '9')
    {
      const uint32_t digit = (uint32_t)(*cursor - '0');
      if (value > (1000000U - digit) / 10U)
      {
        return false;
      }
      value = value * 10U + digit;
      ++cursor;
    }
    parsed[i] = (int32_t)value * sign;
    if (i + 1U < count && *cursor != ' ')
    {
      return false;
    }
  }
  while (*cursor == ' ')
  {
    ++cursor;
  }
  if (*cursor != '\0')
  {
    return false;
  }
  for (uint32_t i = 0U; i < count; ++i)
  {
    values[i] = parsed[i];
  }
  return true;
}
