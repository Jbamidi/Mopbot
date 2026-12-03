/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "board_profile.h"
#include "stm32g0xx_it.h"
#include "wheel_encoders.h"
#include "motor_output.h"
#include "motor_test.h"
#include "robot_control.h"
#include "proximity_sensors.h"
#include "watchdog.h"
#include "cliff_sensors.h"
#include "power_sensors.h"
#include "wheel_odometry.h"
#include "operator_input.h"
#include "inertial_sensors.h"
#if defined(MOPBOT_NUCLEO_G071RB)
#include "nucleo_app.h"
#endif
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  SCB->VTOR = FLASH_BASE;
  __DSB();
  __ISB();
  watchdog_capture_reset();

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* SysTick_IRQn interrupt configuration */
  NVIC_SetPriority(SysTick_IRQn, 3);

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
#if defined(MOPBOT_NUCLEO_G071RB)
  if (!motor_output_init())
  {
    Error_Handler();
  }
  LL_SYSTICK_EnableIT();
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  nucleo_app_run();
#else
  if (!motor_output_init())
  {
    Error_Handler();
  }
  robot_control_init();
  operator_input_init();
  LL_SYSTICK_EnableIT();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  const uint32_t systick_at_start = uptime_ms();
  uint32_t systick_wait = SystemCoreClock / 100U;
  while (uptime_ms() == systick_at_start && systick_wait > 0U)
  {
    systick_wait--;
  }
  if (uptime_ms() == systick_at_start || !watchdog_start())
  {
    Error_Handler();
  }
  if (!wheel_encoders_init())
  {
    Error_Handler();
  }
  wheel_encoders_sample(uptime_ms());
  if (!power_sensors_init())
  {
    (void)debug_uart_write("POWER ADC INIT FAILED; MOTION BLOCKED\r\n");
  }
#if BOARD_HAS_CLIFF_SENSORS
  if (!cliff_sensors_init())
  {
    (void)debug_uart_write("CLIFF ADC INIT FAILED; MOTION BLOCKED\r\n");
  }
#endif
  if (!proximity_sensors_init())
  {
    (void)debug_uart_write("TOF INITIALIZATION FAILED; MOTION BLOCKED\r\n");
  }
  if (!inertial_sensors_init())
  {
    (void)debug_uart_write("INERTIAL SENSOR INIT INCOMPLETE; Y RETRY, N DIAGNOSTICS\r\n");
  }
  if (watchdog_was_reset())
  {
    (void)debug_uart_write("WATCHDOG RESET; FAULT LATCHED; X REQUIRED\r\n");
  }
#if defined(MOPBOT_NUCLEO_HARDWARE)
  (void)debug_uart_write("Mopbot Nucleo HARDWARE; REAL ACTUATORS; ? help; F readiness; DISARMED\r\n");
#else
  (void)debug_uart_write("Mopbot Board D; J17 demo start/stop; CLIFF=DISABLED; ? help; DISARMED\r\n");
#endif
  uint32_t last_heartbeat_ms = uptime_ms();
  uint32_t last_encoder_ms = last_heartbeat_ms;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    operator_input_poll(uptime_ms());
    motor_test_poll(uptime_ms());
    power_sensors_poll(uptime_ms());
#if BOARD_HAS_CLIFF_SENSORS
    cliff_sensors_poll(uptime_ms());
#endif
    proximity_sensors_poll(uptime_ms());
    inertial_sensors_poll(uptime_ms());
    const uint32_t now_ms = uptime_ms();
    motor_test_poll(now_ms);
    if ((uint32_t)(now_ms - last_encoder_ms) >= 100U) {
      last_encoder_ms = now_ms;
      wheel_encoders_sample(now_ms);
#if !MOPBOT_BOARD_D
      const wheel_encoder_snapshot_t feedback = wheel_encoders_snapshot();
      wheel_odometry_update(&feedback, now_ms);
      motor_test_update_speed(now_ms);
#endif
    }
    if ((uint32_t)(now_ms - last_heartbeat_ms) >= 1000U) {
      last_heartbeat_ms = now_ms;
      (void)debug_uart_write("Mopbot alive\r\n");
    }
    watchdog_refresh();
  }
#endif
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  /* HSI configuration and activation */
  LL_RCC_HSI_Enable();
  while(LL_RCC_HSI_IsReady() != 1)
  {
  }

  /* Set AHB prescaler*/
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);

  /* Sysclk activation on the HSI */
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
  {
  }

  /* Set APB1 prescaler*/
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_Init1msTick(16000000);
  /* Update CMSIS variable (which can be updated also through SystemCoreClockUpdate function) */
  LL_SetSystemCoreClock(16000000);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
#if defined(MOPBOT_NUCLEO_G071RB)
  motor_output_stop();
#else
  robot_control_trip_fault(ROBOT_FAULT_INITIALIZATION);
#endif
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
