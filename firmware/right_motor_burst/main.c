/* Mopbot custom STM32G071RBT6 board ONLY. One commanded right-motor PWM burst; first verify UNLOADED. Pump unplugged.
 * Register definitions checked against ST cmsis-device-g0 stm32g071xx.h.
 * No vendor source linked; no HAL, bootloader, option-byte or flash writes.
 */
#include <stdint.h>
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define RCC_IOPENR REG32(0x40021034u)
#define RCC_APBENR1 REG32(0x4002103Cu)
#define TIM1REG(offset) REG32(0x40012C00u + (offset))
#define IWDGREG(offset) REG32(0x40003000u + (offset))
#define TIM3REG(offset) REG32(0x40000400u + (offset))
#define RCC_APBENR2 REG32(0x40021040u)
#define SYSCFG_CFGR1 REG32(0x40010000u)
#define GPIOA 0x50000000u
#define GPIOB 0x50000400u
#define GPIOC 0x50000800u
#define GPIOD 0x50000C00u
#define MODER(p) REG32((p) + 0x00u)
#define OTYPER(p) REG32((p) + 0x04u)
#define PUPDR(p) REG32((p) + 0x0Cu)
#define ODR(p) REG32((p) + 0x14u)
#define BSRR(p) REG32((p) + 0x18u)
#define SYST_CSR REG32(0xE000E010u)
#define SYST_RVR REG32(0xE000E014u)
#define SYST_CVR REG32(0xE000E018u)

struct bringup_status {
    uint32_t magic;          /* +00 4D4F5052 */
    uint32_t tick_ms;        /* +04 polling time */
    uint32_t fault_code;     /* +08 0 OK,1 exception,2 output mismatch,3 nFAULT,4 watchdog init */
    uint32_t outputs_ok;     /* +0C register consistency, NOT electrical feedback */
    uint32_t encoder_count;  /* +10 TIM3 raw 16-bit count */
    uint32_t encoder_ab;     /* +14 raw A/B */
    uint32_t count_changes;  /* +18 observed changes, not edges */
    uint32_t tim3_cr1;       /* +1C */
    uint32_t command;        /* +20 write 1 once per reset; retained */
    uint32_t state;          /* +24 1 ready,2 waking,3 PWM,4 done,5 fault */
    uint32_t elapsed_ms;     /* +28 from wake request */
    uint32_t nfault_high;    /* +2C */
    uint32_t wake_count;     /* +30 */
    uint32_t start_count;    /* +34 encoder count at command */
    uint32_t duty_permille;  /* +38 200 during PWM, zero otherwise */
    uint32_t watchdog_started; /* +3C independent watchdog running */
};
__attribute__((section(".bringup"), used))
volatile struct bringup_status status;

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
void Reset_Handler(void) __attribute__((noreturn));
static void Default_Handler(void) __attribute__((noreturn));

__attribute__((section(".isr_vector"), used))
const uintptr_t vectors[48] = {
    [0] = (uintptr_t)&_estack,
    [1] = (uintptr_t)Reset_Handler,
    [2 ... 47] = (uintptr_t)Default_Handler
};

static void output_low(uint32_t port, unsigned pin, unsigned open_drain)
{
    /* Set latch BEFORE switching the pin to output mode. */
    BSRR(port) = 1u << (pin + 16u);
    if (open_drain) OTYPER(port) |= 1u << pin;
    else OTYPER(port) &= ~(1u << pin);
    PUPDR(port) &= ~(3u << (2u * pin));
    MODER(port) = (MODER(port) & ~(3u << (2u * pin))) | (1u << (2u * pin));
}

static void stop_drive(void)
{
    BSRR(GPIOC) = 0x1F03u << 16; /* Sleep first, including exception path */
    TIM1REG(0x44u) = 0u; /* BDTR MOE off */
    TIM1REG(0x00u) = 0u; /* CR1 stopped */
    TIM1REG(0x20u) = 0u;
    output_low(GPIOA, 9u, 0u);
    BSRR(GPIOA) = 0x0700u << 16;
    BSRR(GPIOD) = 0x0003u << 16;
    status.duty_permille = 0u;
}

static void Default_Handler(void)
{
    stop_drive();
    status.state = 5u;
    status.fault_code = 1u;
    /* No watchdog refresh here; reset returns to command=0, asleep. */
    for (;;) __asm volatile("nop");
}

static uint32_t start_watchdog(void)
{
    RCC_APBENR1 |= 1u << 27; /* DBG clock, clear debugger freeze explicitly */
    (void)RCC_APBENR1;
    REG32(0x40015808u) &= ~(1u << 12); /* IWDG continues during halt */
    REG32(0x4001580Cu) &= ~(1u << 11); /* TIM1 continues during halt */
    IWDGREG(0x00u) = 0xCCCCu;
    status.watchdog_started = 1u;
    IWDGREG(0x00u) = 0x5555u;
    IWDGREG(0x04u) = 4u; /* LSI /64 */
    IWDGREG(0x08u) = 1023u; /* nominal 2.048 s; approximately 1.93--2.22 s */
    for (uint32_t wait = 0u; wait < 1000000u; ++wait) {
        if (!(IWDGREG(0x0Cu) & 7u)) {
            IWDGREG(0x00u) = 0xAAAAu;
            return 1u;
        }
    }
    return 0u; /* Never wake if watchdog setup does not complete. */
}

static void start_pwm(void)
{
    TIM1REG(0x00u) = 0u;
    TIM1REG(0x0Cu) = 0u; /* no DMA/interrupts */
    TIM1REG(0x28u) = 0u; /* PSC */
    TIM1REG(0x2Cu) = 799u; /* HSI16 /800 = 20 kHz */
    TIM1REG(0x30u) = 0u; /* RCR */
    TIM1REG(0x38u) = 160u; /* CCR2: 20 percent */
    TIM1REG(0x18u) = 0x6800u; /* PWM1, OC2 preload; CH1 disabled */
    TIM1REG(0x14u) = 1u;
    TIM1REG(0x10u) = 0u;
    TIM1REG(0x20u) = 0x10u; /* CH2 only, non-inverted, no complementary output */
    REG32(GPIOA + 0x24u) = (REG32(GPIOA + 0x24u) & ~0xF0u) | 0x20u; /* PA9 AF2 */
    MODER(GPIOA) = (MODER(GPIOA) & ~(3u << 18)) | (2u << 18);
    TIM1REG(0x00u) = 0x81u; /* ARPE/CEN */
    TIM1REG(0x44u) = 1u << 15; /* MOE */
    status.duty_permille = 200u;
}

void Reset_Handler(void)
{
    __asm volatile("cpsid i");
    uint32_t *src = &_sidata;
    for (uint32_t *dst = &_sdata; dst < &_edata;) *dst++ = *src++;
    for (uint32_t *dst = &_sbss; dst < &_ebss;) *dst++ = 0u;
    status.magic = 0u;
    status.tick_ms = 0u;
    status.fault_code = 0u;
    status.outputs_ok = 0u;
    status.encoder_count = 0u;
    status.encoder_ab = 0u;
    status.count_changes = 0u;
    status.tim3_cr1 = 0u;
    status.command = 0u;
    status.state = 1u;
    status.elapsed_ms = 0u;
    status.nfault_high = 0u;
    status.wake_count = 0u;
    status.start_count = 0u;
    status.duty_permille = 0u;
    status.watchdog_started = 0u;

    RCC_IOPENR |= (1u << 0) | (1u << 1) | (1u << 2) | (1u << 3);
    (void)RCC_IOPENR;
    output_low(GPIOC, 8u, 0u);  /* Common driver nSLEEP */
    output_low(GPIOA, 8u, 0u);  /* Left PWM */
    output_low(GPIOA, 9u, 0u);  /* Right PWM */
    output_low(GPIOA, 10u, 0u); /* Pump PWM */
    output_low(GPIOD, 0u, 0u); /* Left direction */
    output_low(GPIOD, 1u, 0u); /* Right direction */
    output_low(GPIOC, 12u, 0u); /* Local sensor power disabled */
    output_low(GPIOC, 0u, 0u); /* Cliff emitters disabled */
    output_low(GPIOC, 1u, 0u);
    output_low(GPIOC, 9u, 1u); /* ToF shutdown, open drain */
    output_low(GPIOC, 10u, 1u);
    output_low(GPIOC, 11u, 1u);
    MODER(GPIOD) &= ~(3u << 8); /* PD4 right nFAULT input */
    PUPDR(GPIOD) &= ~(3u << 8); /* external R21 pullup */
    RCC_APBENR2 |= 1u | (1u << 11); /* SYSCFG clock */
    (void)RCC_APBENR2;
    SYSCFG_CFGR1 |= (1u << 9) | (1u << 10); /* UCPD1/2_STROBE */
    /* PA13/PA14 remain untouched. VREFBUF stays disabled at reset default.
     * No PLL/external crystal: reset HSI16 clock; SysTick polled, no IRQs. */
    /* Right encoder: PA6/PA7 AF1 -> TIM3 CH1/CH2, external pullups/series.
     * TIM3 is 16-bit: reverse movement from zero wraps to 0000FFFF. */
    REG32(GPIOA + 0x20u) = (REG32(GPIOA + 0x20u) & ~0xFF000000u) | 0x11000000u;
    PUPDR(GPIOA) &= ~(0xFu << 12);
    MODER(GPIOA) = (MODER(GPIOA) & ~(0xFu << 12)) | (0xAu << 12);
    RCC_APBENR1 |= 1u << 1; /* TIM3EN */
    (void)RCC_APBENR1;
    TIM3REG(0x00u) = 0u; /* CR1: stopped, CKD=0 */
    TIM3REG(0x0Cu) = 0u; /* DIER: no interrupts or DMA */
    TIM3REG(0x20u) = 0u; /* CCER disabled while configuring */
    TIM3REG(0x28u) = 0u; /* PSC=0 */
    TIM3REG(0x2Cu) = 0xFFFFu; /* 16-bit ARR */
    TIM3REG(0x18u) = 0x5151u; /* CCMR1: TI1/TI2 direct, IC1F=IC2F=5 */
    TIM3REG(0x08u) = 3u; /* SMCR SMS=3: quadrature both inputs */
    TIM3REG(0x14u) = 1u; /* EGR UG load prescaler */
    TIM3REG(0x10u) = 0u; /* SR clear */
    TIM3REG(0x24u) = 0u; /* CNT initial zero */
    TIM3REG(0x20u) = 0x11u; /* CCER CC1E/CC2E, non-inverted */
    TIM3REG(0x00u) = 1u; /* CR1 CEN */
    SYST_CSR = 0u;
    SYST_RVR = 16000u - 1u;
    SYST_CVR = 0u;
    SYST_CSR = 5u; /* ENABLE | CLKSOURCE; TICKINT disabled */
    status.magic = 0x4D4F5052u;
    uint32_t wake_started = 0u;
    for (;;) {
        status.nfault_high = (REG32(GPIOD + 0x10u) >> 4) & 1u;
        uint32_t active = (status.state == 2u || status.state == 3u);
        if (active) {
            status.elapsed_ms = status.tick_ms - wake_started;
            if (status.elapsed_ms >= 405u) {
                stop_drive();
                status.state = 4u;
            } else if (status.elapsed_ms >= 5u) {
                if (!status.nfault_high) {
                    stop_drive();
                    status.fault_code = 3u;
                    status.state = 5u;
                } else if (status.state == 2u) {
                    start_pwm();
                    status.state = 3u;
                }
            }
        }
        active = (status.state == 2u || status.state == 3u);
        uint32_t driving = status.state == 3u;
        uint32_t bad = (ODR(GPIOA) & 0x0700u)
                     | (ODR(GPIOC) & 0x1E03u)
                     | ((ODR(GPIOD) & 3u) ^ (active ? 2u : 0u))
                     | ((ODR(GPIOC) & 0x0100u) ^ (active ? 0x0100u : 0u));
        bad |= ((MODER(GPIOA) >> 18) & 3u) ^ (driving ? 2u : 1u);
        bad |= ((MODER(GPIOA) >> 16) & 3u) ^ 1u; /* left PWM stays GPIO-low */
        bad |= ((MODER(GPIOA) >> 20) & 3u) ^ 1u; /* pump PWM stays GPIO-low */
        bad |= (TIM1REG(0x20u) & 0xFFFFu) ^ (driving ? 0x10u : 0u);
        bad |= (TIM1REG(0x00u) & 1u) ^ driving;
        bad |= ((TIM1REG(0x44u) >> 15) & 1u) ^ driving;
        if (driving) bad |= (TIM1REG(0x38u) ^ 160u) | (TIM1REG(0x2Cu) ^ 799u);
        status.outputs_ok = bad == 0u;
        if (bad) {
            stop_drive();
            status.fault_code = 2u;
            status.state = 5u;
        }
        /* No refresh throughout wake/PWM. IWDG bounds a CPU halt or stalled loop.
         * Once stopped, refresh preserves results while healthy code runs. */
        if (status.watchdog_started && status.state != 2u && status.state != 3u)
            IWDGREG(0x00u) = 0xAAAAu;
        if (status.state == 1u && status.command) {
            if (status.command == 1u && !status.fault_code && !status.wake_count) {
                stop_drive();
                if (start_watchdog()) {
                    status.start_count = TIM3REG(0x24u) & 0xFFFFu;
                    BSRR(GPIOD) = 2u; /* Right PH1 before wake; no reverse command */
                    wake_started = status.tick_ms;
                    status.elapsed_ms = 0u;
                    status.wake_count = 1u;
                    status.state = 2u;
                    BSRR(GPIOC) = 1u << 8;
                } else {
                    status.fault_code = 4u;
                    status.state = 5u;
                }
            } else status.command = 0u;
        }
        uint32_t count = TIM3REG(0x24u) & 0xFFFFu;
        if (count != status.encoder_count) ++status.count_changes;
        status.encoder_count = count;
        status.encoder_ab = (REG32(GPIOA + 0x10u) >> 6) & 3u;
        status.tim3_cr1 = TIM3REG(0x00u);
        if (SYST_CSR & (1u << 16)) ++status.tick_ms;
    }
}
