#include "watchdog.h"
#include "motor_output.h"
#include "stm32g0xx.h"
#include "stm32g0xx_it.h"

static bool started;
static bool maintenance;
static bool previous_watchdog_reset;

void watchdog_capture_reset(void)
{
  previous_watchdog_reset = (RCC->CSR & RCC_CSR_IWDGRSTF) != 0U;
  RCC->CSR |= RCC_CSR_RMVF;
}

bool watchdog_was_reset(void)
{
  return previous_watchdog_reset;
}

bool watchdog_start(void)
{
  if (started || maintenance || motor_output_is_armed())
  {
    return false;
  }
  RCC->CSR |= RCC_CSR_LSION;
  uint32_t start_ms = uptime_ms();
  while ((RCC->CSR & RCC_CSR_LSIRDY) == 0U)
  {
    if ((uint32_t)(uptime_ms() - start_ms) >= 100U)
    {
      return false;
    }
  }
  IWDG->KR = 0xCCCCU;
  IWDG->KR = 0x5555U;
  IWDG->PR = 3U;
  IWDG->RLR = 499U;
  IWDG->WINR = 4095U;
  start_ms = uptime_ms();
  while ((IWDG->SR & (IWDG_SR_PVU | IWDG_SR_RVU | IWDG_SR_WVU)) != 0U)
  {
    if ((uint32_t)(uptime_ms() - start_ms) >= 100U)
    {
      return false;
    }
  }
  IWDG->KR = 0xAAAAU;
  started = true;
  return true;
}

void watchdog_refresh(void)
{
  if (!started || maintenance)
  {
    return;
  }
  IWDG->KR = 0xAAAAU;
}

bool watchdog_begin_maintenance(void)
{
  if (maintenance || motor_output_is_armed())
  {
    return false;
  }
  maintenance = true;
  watchdog_service_maintenance();
  return true;
}

void watchdog_service_maintenance(void)
{
  if (started && maintenance && !motor_output_is_armed())
  {
    IWDG->KR = 0xAAAAU;
  }
}

void watchdog_end_maintenance(void)
{
  watchdog_service_maintenance();
  maintenance = false;
}
