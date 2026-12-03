/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
#include "usart.h"

/* USER CODE BEGIN 0 */
static uint8_t tx_buffer[256];
static volatile uint32_t tx_head;
static volatile uint32_t tx_tail;
static uint8_t rx_buffer[128];
static volatile uint32_t rx_head;
static volatile uint32_t rx_tail;
static volatile uint32_t rx_errors;
static volatile bool rx_stop;

/* USER CODE END 0 */

/* USART2 init function */

void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  LL_USART_InitTypeDef USART_InitStruct = {0};

  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  LL_RCC_SetUSARTClockSource(LL_RCC_USART2_CLKSOURCE_PCLK1);

  /* Peripheral clock enable */
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_USART2);

#if defined(MOPBOT_NUCLEO_G071RB) || defined(MOPBOT_NUCLEO_HARDWARE)
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA);
  GPIO_InitStruct.Pin = LL_GPIO_PIN_2;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_1;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  GPIO_InitStruct.Pin = LL_GPIO_PIN_3;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#else
  LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOD);
  /**USART2 GPIO Configuration
  PD5   ------> USART2_TX
  PD6   ------> USART2_RX
  */
  GPIO_InitStruct.Pin = LL_GPIO_PIN_5;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
  LL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = LL_GPIO_PIN_6;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_0;
  LL_GPIO_Init(GPIOD, &GPIO_InitStruct);

#endif

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  USART_InitStruct.PrescalerValue = LL_USART_PRESCALER_DIV1;
  USART_InitStruct.BaudRate = 115200;
  USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
  USART_InitStruct.StopBits = LL_USART_STOPBITS_1;
  USART_InitStruct.Parity = LL_USART_PARITY_NONE;
  USART_InitStruct.TransferDirection = LL_USART_DIRECTION_TX_RX;
  USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
  USART_InitStruct.OverSampling = LL_USART_OVERSAMPLING_16;
  LL_USART_Init(USART2, &USART_InitStruct);
  LL_USART_DisableFIFO(USART2);
  LL_USART_ConfigAsyncMode(USART2);

  /* USER CODE BEGIN WKUPType USART2 */

  /* USER CODE END WKUPType USART2 */

  LL_USART_Enable(USART2);

  /* Polling USART2 initialisation */
  while((!(LL_USART_IsActiveFlag_TEACK(USART2))) || (!(LL_USART_IsActiveFlag_REACK(USART2))))
  {
  }
  /* USER CODE BEGIN USART2_Init 2 */
  LL_USART_DisableIT_TXE_TXFNF(USART2);
  LL_USART_EnableIT_RXNE_RXFNE(USART2);
  LL_USART_EnableIT_ERROR(USART2);
  NVIC_SetPriority(USART2_IRQn, 1);
  NVIC_ClearPendingIRQ(USART2_IRQn);
  NVIC_EnableIRQ(USART2_IRQn);

  /* USER CODE END USART2_Init 2 */

}

/* USER CODE BEGIN 1 */
bool debug_uart_write(const char *text)
{
  if (text == 0)
  {
    return false;
  }
  uint32_t length = 0;
  while (length < sizeof(tx_buffer) && text[length] != '\0')
  {
    length++;
  }
  if (length == sizeof(tx_buffer))
  {
    return false;
  }
  if (length == 0U)
  {
    return true;
  }
  const uint32_t primask = __get_PRIMASK();
  __disable_irq();
  uint32_t head = tx_head;
  const uint32_t free_bytes = (tx_tail + sizeof(tx_buffer) - head - 1U) % sizeof(tx_buffer);
  if (length > free_bytes) {
    __set_PRIMASK(primask);
    return false;
  }
  __set_PRIMASK(primask);
  for (uint32_t i = 0; i < length; i++) {
    tx_buffer[head] = (uint8_t)text[i];
    head = (head + 1U) % sizeof(tx_buffer);
  }
  __disable_irq();
  __DMB();
  tx_head = head;
  LL_USART_EnableIT_TXE_TXFNF(USART2);
  __set_PRIMASK(primask);
  return true;
}

bool debug_uart_read(uint8_t *byte)
{
  if (byte == 0 || rx_tail == rx_head)
  {
    return false;
  }
  __DMB();
  *byte = rx_buffer[rx_tail];
  __DMB();
  rx_tail = (rx_tail + 1U) % sizeof(rx_buffer);
  return true;
}
void debug_uart_discard_rx(void)
{
  const uint32_t mask = __get_PRIMASK();
  __disable_irq();
  rx_tail = rx_head;
  __set_PRIMASK(mask);
}

uint32_t debug_uart_take_rx_error(void)
{
  const uint32_t mask = __get_PRIMASK();
  __disable_irq();
  const uint32_t error = rx_errors;
  rx_errors = 0U;
  if (error != 0U)
  {
    rx_tail = rx_head;
  }
  __set_PRIMASK(mask);
  return error;
}
bool debug_uart_take_stop(void)
{
  const uint32_t mask = __get_PRIMASK();
  __disable_irq();
  const bool stop = rx_stop;
  rx_stop = false;
  if (stop)
  {
    rx_tail = rx_head;
  }
  __set_PRIMASK(mask);
  return stop;
}
void debug_uart_irq(void)
{
  const uint32_t errors = USART2->ISR & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE);
  if (errors != 0U) {
    USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    rx_errors |= errors;
  }
  if (LL_USART_IsActiveFlag_RXNE_RXFNE(USART2)) {
    const uint8_t byte = LL_USART_ReceiveData8(USART2);
    if (byte == 'S')
    {
      rx_stop = true;
    }
    else if (rx_errors == 0U) {
      const uint32_t next = (rx_head + 1U) % sizeof(rx_buffer);
      if (next == rx_tail)
      {
        rx_errors |= DEBUG_UART_RX_BUFFER_FULL;
      }
      else
      {
        rx_buffer[rx_head] = byte;
        __DMB();
        rx_head = next;
      }
    }
  }
  if (LL_USART_IsEnabledIT_TXE_TXFNF(USART2) && LL_USART_IsActiveFlag_TXE_TXFNF(USART2)) {
    if (tx_tail != tx_head) {
      LL_USART_TransmitData8(USART2, tx_buffer[tx_tail]);
      tx_tail = (tx_tail + 1U) % sizeof(tx_buffer);
    }
    if (tx_tail == tx_head)
    {
      LL_USART_DisableIT_TXE_TXFNF(USART2);
    }
  }
}

/* USER CODE END 1 */

