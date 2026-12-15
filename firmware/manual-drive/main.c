#include "manual_control.h"
#include <stddef.h>
#include "stm32g0xx.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"

#define SYSTEM_CLOCK_HZ 16000000U
#define UART_BAUD_RATE 115200U
#define PWM_PERIOD_TICKS 800U
#define ACTUATOR_ENABLE_PIN LL_GPIO_PIN_8
#define LEFT_DIRECTION_PIN LL_GPIO_PIN_0
#define RIGHT_DIRECTION_PIN LL_GPIO_PIN_1
#define UART_ERRORS (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)
#define UART_READ_LIMIT 32U

static volatile uint32_t milliseconds;
static const char *serial_message;
static const char *pending_message;

void SysTick_Handler(void)
{
    milliseconds++;
}

static void configure_low_output(GPIO_TypeDef *port, uint32_t pin)
{
    LL_GPIO_ResetOutputPin(port, pin);
    LL_GPIO_SetPinPull(port, pin, LL_GPIO_PULL_NO);
    LL_GPIO_SetPinOutputType(port, pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_OUTPUT);
}

static void configure_input(GPIO_TypeDef *port, uint32_t pin, uint32_t pull)
{
    LL_GPIO_SetPinPull(port, pin, pull);
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_INPUT);
}

static void configure_pins(void)
{
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOB | LL_IOP_GRP1_PERIPH_GPIOC |
                            LL_IOP_GRP1_PERIPH_GPIOD);
    configure_low_output(GPIOC, ACTUATOR_ENABLE_PIN);
    configure_low_output(GPIOA, LL_GPIO_PIN_8);
    configure_low_output(GPIOA, LL_GPIO_PIN_9);
    configure_low_output(GPIOA, LL_GPIO_PIN_10);
    configure_low_output(GPIOD, LEFT_DIRECTION_PIN);
    configure_low_output(GPIOD, RIGHT_DIRECTION_PIN);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    SYSCFG->CFGR1 |= SYSCFG_CFGR1_UCPD1_STROBE | SYSCFG_CFGR1_UCPD2_STROBE;
    configure_input(GPIOC, LL_GPIO_PIN_2, LL_GPIO_PULL_UP);
    configure_input(GPIOC, LL_GPIO_PIN_3, LL_GPIO_PULL_UP);
    configure_input(GPIOD, LL_GPIO_PIN_9, LL_GPIO_PULL_UP);
    configure_input(GPIOB, LL_GPIO_PIN_13, LL_GPIO_PULL_NO);
    configure_input(GPIOD, LL_GPIO_PIN_4, LL_GPIO_PULL_NO);
    configure_input(GPIOD, LL_GPIO_PIN_8, LL_GPIO_PULL_NO);
}

static void configure_pwm(void)
{
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM1);
    TIM1->CR1 = 0U;
    TIM1->CCER = 0U;
    TIM1->BDTR = 0U;
    TIM1->PSC = 0U;
    TIM1->ARR = PWM_PERIOD_TICKS - 1U;
    TIM1->CCR1 = 0U;
    TIM1->CCR2 = 0U;
    TIM1->CCR3 = 0U;
    TIM1->CCMR1 = TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2 | TIM_CCMR1_OC1PE | TIM_CCMR1_OC2M_1 |
                  TIM_CCMR1_OC2M_2 | TIM_CCMR1_OC2PE;
    TIM1->CCMR2 = 0U;
    TIM1->EGR = TIM_EGR_UG;
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_8, LL_GPIO_AF_2);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_9, LL_GPIO_AF_2);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_8, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);
    TIM1->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E;
    TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
}

static void configure_uart(void)
{
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_USART2);
    LL_GPIO_SetAFPin_0_7(GPIOD, LL_GPIO_PIN_5, LL_GPIO_AF_0);
    LL_GPIO_SetAFPin_0_7(GPIOD, LL_GPIO_PIN_6, LL_GPIO_AF_0);
    LL_GPIO_SetPinOutputType(GPIOD, LL_GPIO_PIN_5, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinPull(GPIOD, LL_GPIO_PIN_6, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(GPIOD, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOD, LL_GPIO_PIN_6, LL_GPIO_MODE_ALTERNATE);
    RCC->CCIPR &= ~RCC_CCIPR_USART2SEL;
    USART2->CR1 = 0U;
    USART2->CR2 = 0U;
    USART2->CR3 = 0U;
    USART2->PRESC = 0U;
    USART2->BRR = (SYSTEM_CLOCK_HZ + UART_BAUD_RATE / 2U) / UART_BAUD_RATE;
    USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    USART2->CR1 = USART_CR1_FIFOEN | USART_CR1_TE | USART_CR1_RE;
    USART2->CR1 |= USART_CR1_UE;
}

static void report(const char *message)
{
    pending_message = message;
}

static void poll_serial_output(void)
{
    if ((USART2->ISR & USART_ISR_TXE_TXFNF) == 0U)
    {
        return;
    }
    if (serial_message == NULL || *serial_message == '\0')
    {
        serial_message = pending_message;
        pending_message = NULL;
    }
    if (serial_message != NULL)
    {
        USART2->TDR = (uint8_t)*serial_message++;
    }
}

static const char *stop_input(void)
{
    const uint32_t bumpers = GPIOC->IDR;
    if ((bumpers & LL_GPIO_PIN_2) == 0U)
    {
        return "STOPPED: left bumper (J15).\r\n";
    }
    if ((bumpers & LL_GPIO_PIN_3) == 0U)
    {
        return "STOPPED: right bumper (J16).\r\n";
    }
    if ((GPIOD->IDR & LL_GPIO_PIN_9) == 0U)
    {
        return "STOPPED: stop input (J17).\r\n";
    }
    return NULL;
}

static const char *driver_fault(void)
{
    const uint32_t faults = GPIOD->IDR;
    if ((GPIOB->IDR & LL_GPIO_PIN_13) == 0U)
    {
        return "STOPPED: left wheel driver fault.\r\n";
    }
    if ((faults & LL_GPIO_PIN_4) == 0U)
    {
        return "STOPPED: right wheel driver fault.\r\n";
    }
    if ((faults & LL_GPIO_PIN_8) == 0U)
    {
        return "STOPPED: pump driver fault on shared enable.\r\n";
    }
    return NULL;
}

static void update_control(manual_control_t *control, uint32_t now_ms)
{
    const char *stop_reason = stop_input();
    const char *fault_reason = driver_fault();
    const bool was_recovering = control->recovering;
    const manual_phase_t previous_phase = control->phase;
    manual_control_update(control, stop_reason != NULL, fault_reason != NULL, now_ms);
    if (!was_recovering && control->recovering)
    {
        if (stop_reason != NULL)
        {
            report(stop_reason);
        }
        else
        {
            report(fault_reason);
        }
    }
    else if (previous_phase == MANUAL_WAKING && control->phase == MANUAL_RUNNING)
    {
        report("DRIVING\r\n");
    }
}

static const char *uart_error_message(uint32_t errors)
{
    if ((errors & USART_ISR_FE) != 0U)
    {
        return "STOPPED: UART framing error.\r\n";
    }
    if ((errors & USART_ISR_NE) != 0U)
    {
        return "STOPPED: UART line noise detected.\r\n";
    }
    if ((errors & USART_ISR_PE) != 0U)
    {
        return "STOPPED: UART parity error.\r\n";
    }
    if ((errors & USART_ISR_ORE) != 0U)
    {
        return "STOPPED: UART hardware overrun.\r\n";
    }
    return "STOPPED: too many queued UART bytes.\r\n";
}

static void read_commands(manual_control_t *control, uint32_t now_ms)
{
    char command = 0;
    bool must_stop = false;
    uint32_t uart_errors = 0U;
    bool invalid_byte = false;
    for (uint32_t i = 0U; i < UART_READ_LIMIT; i++)
    {
        const uint32_t status = USART2->ISR;
        if ((status & UART_ERRORS) != 0U)
        {
            USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
            uart_errors |= status & UART_ERRORS;
        }
        if ((status & USART_ISR_RXNE_RXFNE) == 0U)
        {
            break;
        }
        const char next = manual_command_lowercase((char)(USART2->RDR & 0xFFU));
        if (manual_command_is_direction(next))
        {
            command = next;
        }
        else if (next == ' ' || next == 'x')
        {
            must_stop = true;
        }
        else
        {
            invalid_byte = true;
        }
    }
    const bool excess_bytes = (USART2->ISR & USART_ISR_RXNE_RXFNE) != 0U;
    if (uart_errors != 0U || excess_bytes || invalid_byte)
    {
        USART2->RQR = USART_RQR_RXFRQ;
        manual_control_trip(control, now_ms);
        if (uart_errors != 0U || excess_bytes)
        {
            report(uart_error_message(uart_errors));
        }
        else
        {
            report("STOPPED: invalid UART byte. Release keys before retrying.\r\n");
        }
    }
    else if (must_stop)
    {
        const char *reason = stop_input();
        manual_control_command(control, ' ', reason != NULL, now_ms);
        if (control->ready)
        {
            report("READY: stopped. WASD ready.\r\n");
        }
        else if (reason != NULL)
        {
            report(reason);
        }
        else
        {
            report("LOCKED: wait for inputs to settle, then press Space.\r\n");
        }
    }
    else if (command != 0)
    {
        manual_control_command(control, command, stop_input() != NULL, now_ms);
    }
}

static void apply_outputs(const manual_control_t *control)
{
    if (control->phase == MANUAL_OFF)
    {
        LL_GPIO_ResetOutputPin(GPIOC, ACTUATOR_ENABLE_PIN);
        TIM1->BDTR = 0U;
    }
    uint32_t compare = 0U;
    if (control->phase == MANUAL_RUNNING)
    {
        if (control->left * MOPBOT_LEFT_FORWARD_SIGN > 0)
        {
            LL_GPIO_SetOutputPin(GPIOD, LEFT_DIRECTION_PIN);
        }
        else
        {
            LL_GPIO_ResetOutputPin(GPIOD, LEFT_DIRECTION_PIN);
        }
        if (control->right * MOPBOT_RIGHT_FORWARD_SIGN > 0)
        {
            LL_GPIO_SetOutputPin(GPIOD, RIGHT_DIRECTION_PIN);
        }
        else
        {
            LL_GPIO_ResetOutputPin(GPIOD, RIGHT_DIRECTION_PIN);
        }
        compare = PWM_PERIOD_TICKS * MOPBOT_DRIVE_DUTY_PERCENT / 100U;
    }
    if (TIM1->CCR1 != compare || TIM1->CCR2 != compare)
    {
        TIM1->CCR1 = compare;
        TIM1->CCR2 = compare;
        TIM1->EGR = TIM_EGR_UG;
    }
    if (control->phase != MANUAL_OFF)
    {
        TIM1->BDTR = TIM_BDTR_MOE;
        LL_GPIO_SetOutputPin(GPIOC, ACTUATOR_ENABLE_PIN);
    }
}

static void start_watchdog(void)
{
    IWDG->KR = 0xCCCCU;
    IWDG->KR = 0x5555U;
    IWDG->PR = 3U;
    IWDG->RLR = 499U;
    while (IWDG->SR != 0U)
    {
    }
    IWDG->KR = 0xAAAAU;
}

int main(void)
{
    configure_pins();
    SystemCoreClockUpdate();
    if (SystemCoreClock != SYSTEM_CLOCK_HZ || (RCC->CFGR & (RCC_CFGR_HPRE | RCC_CFGR_PPRE)) != 0U || SysTick_Config(SystemCoreClock / 1000U) != 0U)
    {
        for (;;)
        {
        }
    }
    configure_pwm();
    configure_uart();
    start_watchdog();
    report("Mopbot MANUAL: WASD stays active until stopped. X or Space stops.\r\n");
    manual_control_t control;
    manual_control_init(&control, milliseconds);
    uint32_t last_tick = milliseconds;
    for (;;)
    {
        const uint32_t now_ms = milliseconds;
        update_control(&control, now_ms);
        apply_outputs(&control);
        read_commands(&control, now_ms);
        update_control(&control, now_ms);
        apply_outputs(&control);
        poll_serial_output();
        if (now_ms != last_tick)
        {
            IWDG->KR = 0xAAAAU;
            last_tick = now_ms;
        }
    }
}
