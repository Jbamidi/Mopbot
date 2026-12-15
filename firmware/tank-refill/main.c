#include <stdbool.h>
#include "stm32g0xx.h"
#include "stm32g0xx_ll_bus.h"
#include "stm32g0xx_ll_gpio.h"

#define BUMPER_PINS (LL_GPIO_PIN_2 | LL_GPIO_PIN_3)
#define ACTUATOR_ENABLE_PIN LL_GPIO_PIN_8
#define PUMP_FAULT_PIN LL_GPIO_PIN_8
#define SWITCH_DEBOUNCE_MS 20U
#define DRIVER_WAKE_MS 5U
#define SYSTEM_CLOCK_HZ 16000000U
#define PWM_PERIOD_TICKS 800U

typedef enum
{
    WAIT_RELEASE,
    READY,
    WAKING,
    PUMPING
} refill_state_t;

static volatile uint32_t milliseconds;

void SysTick_Handler(void)
{
    milliseconds++;
}

static void configure_low_output(GPIO_TypeDef *port, uint32_t pin)
{
    LL_GPIO_ResetOutputPin(port, pin);
    LL_GPIO_SetPinOutputType(port, pin, LL_GPIO_OUTPUT_PUSHPULL);
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_OUTPUT);
}

static void stop_pump(void)
{
    LL_GPIO_ResetOutputPin(GPIOC, ACTUATOR_ENABLE_PIN);
    TIM1->CCR3 = 0U;
}

static void configure_pins(void)
{
    LL_IOP_GRP1_EnableClock(LL_IOP_GRP1_PERIPH_GPIOA | LL_IOP_GRP1_PERIPH_GPIOC | LL_IOP_GRP1_PERIPH_GPIOD);
    configure_low_output(GPIOC, ACTUATOR_ENABLE_PIN);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
    SYSCFG->CFGR1 |= SYSCFG_CFGR1_UCPD1_STROBE | SYSCFG_CFGR1_UCPD2_STROBE;
    configure_low_output(GPIOA, LL_GPIO_PIN_8);
    configure_low_output(GPIOA, LL_GPIO_PIN_9);
    configure_low_output(GPIOA, LL_GPIO_PIN_10);
    configure_low_output(GPIOD, LL_GPIO_PIN_0);
    configure_low_output(GPIOD, LL_GPIO_PIN_1);
    LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_2, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_3, LL_GPIO_PULL_UP);
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_2, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_3, LL_GPIO_MODE_INPUT);
    LL_GPIO_SetPinPull(GPIOD, PUMP_FAULT_PIN, LL_GPIO_PULL_NO);
    LL_GPIO_SetPinMode(GPIOD, PUMP_FAULT_PIN, LL_GPIO_MODE_INPUT);
}

static void configure_pwm(void)
{
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM1);
    TIM1->PSC = 0U;
    TIM1->ARR = PWM_PERIOD_TICKS - 1U;
    TIM1->CCR3 = 0U;
    TIM1->CCMR2 = TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2;
    TIM1->EGR = TIM_EGR_UG;
    TIM1->CCER = TIM_CCER_CC3E;
    TIM1->BDTR = TIM_BDTR_MOE;
    TIM1->CR1 = TIM_CR1_CEN;
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_10, LL_GPIO_AF_2);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE);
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
    if (SystemCoreClock != SYSTEM_CLOCK_HZ || (RCC->CFGR & RCC_CFGR_PPRE) != 0U || SysTick_Config(SystemCoreClock / 1000U) != 0U)
    {
        for (;;)
        {
        }
    }
    configure_pwm();
    start_watchdog();

    refill_state_t state = WAIT_RELEASE;
    bool held = false;
    uint32_t changed_ms = milliseconds;
    uint32_t wake_ms = 0U;
    uint32_t last_tick = milliseconds;

    for (;;)
    {
        const uint32_t now = milliseconds;
        const bool pressed = (GPIOC->IDR & BUMPER_PINS) != BUMPER_PINS;
        if (pressed != held)
        {
            held = pressed;
            changed_ms = now;
        }
        const bool settled = (uint32_t)(now - changed_ms) >= SWITCH_DEBOUNCE_MS;
        const bool driver_ok = LL_GPIO_IsInputPinSet(GPIOD, PUMP_FAULT_PIN) != 0U;

        const bool button_released = !held && (state == WAKING || state == PUMPING);
        const bool pump_fault = state == PUMPING && !driver_ok;
        if (button_released || pump_fault)
        {
            stop_pump();
            state = WAIT_RELEASE;
        }
        else
        {
            switch (state)
            {
                case WAIT_RELEASE:
                    if (!held && settled)
                    {
                        state = READY;
                    }
                    break;
                case READY:
                    if (held && settled)
                    {
                        LL_GPIO_SetOutputPin(GPIOC, ACTUATOR_ENABLE_PIN);
                        wake_ms = now;
                        state = WAKING;
                    }
                    break;
                case WAKING:
                    if ((uint32_t)(now - wake_ms) < DRIVER_WAKE_MS)
                    {
                        break;
                    }
                    if (driver_ok)
                    {
                        TIM1->CCR3 = PWM_PERIOD_TICKS * MOPBOT_PUMP_DUTY_PERCENT / 100U;
                        state = PUMPING;
                    }
                    else
                    {
                        stop_pump();
                        state = WAIT_RELEASE;
                    }
                    break;
                case PUMPING:
                    break;
            }
        }

        if (now != last_tick)
        {
            IWDG->KR = 0xAAAAU;
            last_tick = now;
        }
    }
}
