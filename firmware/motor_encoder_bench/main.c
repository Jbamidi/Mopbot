/* NUCLEO-G071RB, one L298N channel, one SPG30E-GR131.
 * Replace the main.c of a separate STM32G071RB CubeIDE project.
 * CMSIS register access; no HAL initialization or CubeMX peripheral setup.
 * PA8/D7 -> ENA; PA9/D8 -> IN1; PC7/D9 -> IN2.
 * PA0/A0 <- encoder A; PA1/A1 <- encoder B; USART2 PA2/PA3 -> ST-LINK VCP.
 * Motors remain off until a serial command. Hardware: 10k ENA pull-down.
 * A debugger halt can leave PWM running: disconnect motor supply to stop.
 */
#include "stm32g0xx.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

static uint32_t time_ms, previous_count;
static uint16_t previous_time;
static int64_t total_count, report_count;
static uint32_t counts_per_rev = 8384; /* PROVISIONAL: calibrate physically. */
static uint32_t report_time, stop_time, start_time, motion_time;
static unsigned duty, requested_duty;
static int direction, requested_direction;
static int pending;

static void gpio_mode(GPIO_TypeDef *port, unsigned pin, unsigned mode,
                      unsigned alternate)
{
    port->MODER = (port->MODER & ~(3UL << (pin * 2))) | (mode << (pin * 2));
    port->PUPDR &= ~(3UL << (pin * 2)); /* External encoder pull-ups. */
    port->OTYPER &= ~(1UL << pin);
    unsigned shift = (pin % 8) * 4;
    port->AFR[pin / 8] = (port->AFR[pin / 8] & ~(15UL << shift)) |
                        (alternate << shift);
}

static void hardware_init(void)
{
    SysTick->CTRL = 0;
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) {}
    RCC->CFGR &= ~RCC_CFGR_SW; /* HSI system clock. */
    while (RCC->CFGR & RCC_CFGR_SWS) {}
    RCC->CR &= ~RCC_CR_HSIDIV;
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE);
    SystemCoreClock = 16000000;

    RCC->IOPENR |= RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOCEN;
    RCC->APBENR2 |= RCC_APBENR2_SYSCFGEN | RCC_APBENR2_TIM1EN |
                    RCC_APBENR2_TIM14EN;
    RCC->APBENR1 |= RCC_APBENR1_TIM2EN | RCC_APBENR1_USART2EN;
    (void)RCC->APBENR1;
    SYSCFG->CFGR1 |= SYSCFG_CFGR1_UCPD1_STROBE | SYSCFG_CFGR1_UCPD2_STROBE;
    SYSCFG->CFGR1 &= ~(SYSCFG_CFGR1_PA11_RMP | SYSCFG_CFGR1_PA12_RMP);

    GPIOA->BSRR = (1UL << (8 + 16)) | (1UL << (9 + 16));
    GPIOC->BSRR = 1UL << (7 + 16);
    gpio_mode(GPIOA, 8, 1, 0); /* ENA low until timer configured. */
    gpio_mode(GPIOA, 9, 1, 0);
    gpio_mode(GPIOC, 7, 1, 0);
    gpio_mode(GPIOA, 0, 2, 2);
    gpio_mode(GPIOA, 1, 2, 2);
    gpio_mode(GPIOA, 2, 2, 1);
    gpio_mode(GPIOA, 3, 2, 1);

    RCC->CCIPR &= ~RCC_CCIPR_USART2SEL; /* PCLK = 16 MHz. */
    USART2->CR1 = 0;
    USART2->CR2 = 0;
    USART2->CR3 = 0;
    USART2->BRR = 139; /* 115200, 8N1. */
    USART2->CR1 = USART_CR1_UE | USART_CR1_RE | USART_CR1_TE;

    TIM2->CR1 = 0;
    TIM2->PSC = 0;
    TIM2->ARR = UINT32_MAX;
    TIM2->CCMR1 = (1UL << 0) | (1UL << 8) | (4UL << 4) | (4UL << 12);
    TIM2->CCER = TIM_CCER_CC1E | TIM_CCER_CC2E;
    TIM2->SMCR = 3; /* Encoder mode 3: both inputs, x4 counting. */
    TIM2->EGR = TIM_EGR_UG;
    TIM2->CNT = 0;
    TIM2->CR1 = TIM_CR1_CEN;

    TIM1->CR1 = 0;
    TIM1->PSC = 15;
    TIM1->ARR = 999; /* 1 kHz PWM; CCR1=1000 is continuously high. */
    TIM1->CCR1 = 0;
    TIM1->CCMR1 = (6UL << 4) | TIM_CCMR1_OC1PE;
    TIM1->CCER = TIM_CCER_CC1E;
    TIM1->BDTR = TIM_BDTR_MOE;
    TIM1->EGR = TIM_EGR_UG;
    TIM1->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;
    gpio_mode(GPIOA, 8, 2, 2);

    TIM14->PSC = 15999;
    TIM14->ARR = 65535;
    TIM14->EGR = TIM_EGR_UG;
    TIM14->CNT = 0;
    TIM14->CR1 = TIM_CR1_CEN;
}

static void update_measurements(void)
{
    uint16_t now = (uint16_t)TIM14->CNT;
    time_ms += (uint16_t)(now - previous_time);
    previous_time = now;
    uint32_t count = TIM2->CNT;
    uint32_t difference = count - previous_count;
    int64_t delta = difference <= INT32_MAX ? (int64_t)difference :
                   (int64_t)difference - 4294967296LL;
    total_count += delta;
    previous_count = count;
    if (delta != 0) motion_time = time_ms;
}

static void puts_uart(const char *text)
{
    while (*text) {
        while (!(USART2->ISR & USART_ISR_TXE_TXFNF)) {}
        USART2->TDR = (uint8_t)*text++;
    }
}

static void stop_motor(void)
{
    TIM1->CCR1 = 0;
    /* Force immediate low, including the preloaded compare register. */
    TIM1->EGR = TIM_EGR_UG;
    duty = requested_duty = 0;
    pending = 0;
    GPIOA->BSRR = 1UL << (9 + 16);
    GPIOC->BSRR = 1UL << (7 + 16);
}

static void help(void)
{
    puts_uart("Commands (Enter after each): f 25 3, r 25 3, s, z, c 8384, h\r\n"
              "f/r DUTY_PERCENT SECONDS: 1..100%, 1..30s. Default 3s.\r\n"
              "s or !: coast stop; z: zero total while stopped; c: measured CPR\r\n"
              "RPM is provisional until counts/rev is measured.\r\n"
              "CSV: ms,direction,duty,total_counts,delta,dt_ms,rpm_x100,A,B\r\n");
}

static void command(const char *line)
{
    unsigned percent = 0, seconds = 3, cpr = 0;
    char operation = 0, trailing = 0;
    if (line[0] == 's' && line[1] == 0) {
        stop_motor(); puts_uart("STOP\r\n"); return;
    }
    if (line[0] == 'h' && line[1] == 0) { help(); return; }
    if (line[0] == 'z' && line[1] == 0) {
        if (duty || pending) { puts_uart("Stop before zeroing\r\n"); return; }
        update_measurements();
        total_count = report_count = 0;
        report_time = time_ms;
        puts_uart("ZERO\r\n"); return;
    }
    if (sscanf(line, "c %u %c", &cpr, &trailing) == 1 &&
        cpr >= 100 && cpr <= 1000000) {
        counts_per_rev = cpr; puts_uart("CPR set (RAM only)\r\n"); return;
    }
    int fields = sscanf(line, " %c %u %u %c", &operation, &percent,
                        &seconds, &trailing);
    if ((fields == 2 || fields == 3) && (operation == 'f' || operation == 'r') &&
        percent >= 1 && percent <= 100 && seconds >= 1 && seconds <= 30) {
        stop_motor();
        requested_direction = operation == 'f' ? 1 : -1;
        requested_duty = percent;
        /* Every command gets a 500ms coast interval before applying polarity. */
        start_time = time_ms + 500;
        stop_time = start_time + seconds * 1000;
        pending = 1;
        puts_uart("ARMED: starts after 500ms coast; automatic timed stop\r\n");
        return;
    }
    stop_motor(); puts_uart("Invalid command: stopped. h for help\r\n");
}

int main(void)
{
    char line[48], output[192];
    unsigned length = 0;
    hardware_init();
    stop_motor();
    puts_uart("\r\nMOTOR/ENCODER BENCH: OFF. Supply initially disconnected.\r\n");
    help();
    for (;;) {
        update_measurements();
        if (USART2->ISR & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)) {
            USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
            stop_motor(); length = 0;
            puts_uart("UART ERROR: stopped\r\n");
        }
        if (USART2->ISR & USART_ISR_RXNE_RXFNE) {
            char byte = (char)USART2->RDR;
            if (byte == '!') {
                stop_motor(); length = 0; puts_uart("STOP\r\n");
            } else if (byte == '\r' || byte == '\n') {
                if (length) { line[length] = 0; command(line); length = 0; }
            } else if (byte == '\b' || byte == 127) {
                if (length) --length;
            } else if (byte >= 32 && byte <= 126) {
                if (length < sizeof(line) - 1) line[length++] = byte;
                else { length = 0; stop_motor(); puts_uart("Line too long: STOP\r\n"); }
            }
        }
        if (pending && (int32_t)(time_ms - start_time) >= 0) {
            direction = requested_direction;
            GPIOA->BSRR = direction > 0 ? 1UL << 9 : 1UL << (9 + 16);
            GPIOC->BSRR = direction > 0 ? 1UL << (7 + 16) : 1UL << 7;
            duty = requested_duty;
            TIM1->CCR1 = duty * 10;
            motion_time = time_ms;
            pending = 0;
        }
        if (duty && (int32_t)(time_ms - stop_time) >= 0) {
            stop_motor(); puts_uart("TIMED STOP\r\n");
        }
        if (duty && time_ms - motion_time >= 1000) {
            stop_motor();
            puts_uart("NO ENCODER MOTION FOR 1s: STOP (stall, low duty or wiring)\r\n");
        }
        if (time_ms - report_time >= 100) {
            uint32_t dt = time_ms - report_time;
            int64_t delta = total_count - report_count;
            int64_t rpm_x100 = delta * 6000000LL / ((int64_t)counts_per_rev * dt);
            snprintf(output, sizeof(output), "%lu,%d,%u,%lld,%lld,%lu,%lld,%u,%u\r\n",
                     (unsigned long)time_ms, direction, duty, (long long)total_count,
                     (long long)delta, (unsigned long)dt, (long long)rpm_x100,
                     (unsigned)(GPIOA->IDR & 1), (unsigned)((GPIOA->IDR >> 1) & 1));
            puts_uart(output);
            report_count = total_count;
            report_time = time_ms;
        }
    }
}

void Error_Handler(void)
{
    stop_motor();
    for (;;) {}
}
