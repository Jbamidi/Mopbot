/* Mopbot custom STM32G071RBT6 board ONLY. UNLOADED static output test. MOTOR/PUMP MUST BE UNPLUGGED.
 * Register definitions checked against ST cmsis-device-g0 stm32g071xx.h.
 * No vendor source linked; no HAL, bootloader, option-byte or flash writes.
 */
#include <stdint.h>
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define RCC_IOPENR REG32(0x40021034u)
#define RCC_APBENR1 REG32(0x4002103Cu)
#define TIM2REG(offset) REG32(0x40000000u + (offset))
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
    uint32_t magic;       /* +0: 0x4D4F5044 when initialized */
    uint32_t tick_ms;     /* +4: increments while running; wraps after ~49 days */
    uint32_t fault_code;  /* +8: 0 normally; 1 unexpected exception; 2 ODR fault */
    uint32_t outputs_ok; /* +12: 1 when selected output latches are all low */
    uint32_t encoder_count; /* +16: TIM2 count, wraps; negative direction displays FFFF... */
    uint32_t encoder_ab; /* +20: bit0=A/PA0, bit1=B/PA1; 0..3 */
    uint32_t count_changes; /* +24: observed count changes, NOT exact edge count */
    uint32_t tim2_cr1; /* +28: snapshot; bit0 CEN, bit4 DIR */
    uint32_t command; /* +32: write 1=PH0 or 2=PH1; latched until reset */
    uint32_t state; /* +36: 1 asleep,2 waking,3 UNLOADED drive,4 done/asleep,5 fault */
    uint32_t elapsed_ms; /* +40: software-timed test window, NOT independent watchdog */
    uint32_t nfault_high; /* +44: actual PB13 input; 1 high,0 low */
    uint32_t wake_count; /* +48: maximum one wake accepted per reset */
    uint32_t selected_ph; /* +52: selected PH, 0 or 1 */
    uint32_t en_high; /* +56: actual GPIOA ODR bit8 */
    uint32_t ph_high; /* +60: actual GPIOD ODR bit0 */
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

static void Default_Handler(void)
{
    BSRR(GPIOC) = 1u << 24; /* nSLEEP low on unexpected exception */
    BSRR(GPIOA) = 0x0700u << 16;
    BSRR(GPIOD) = 0x0003u << 16;
    status.command = 0u;
    status.state = 5u;
    status.fault_code = 1u;
    /* No handler enables drive; reset required after an exception. */
    for (;;) __asm volatile("nop");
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
    status.tim2_cr1 = 0u;
    status.command = 0u;
    status.state = 1u;
    status.elapsed_ms = 0u;
    status.nfault_high = 0u;
    status.wake_count = 0u;
    status.selected_ph = 0u;
    status.en_high = 0u;
    status.ph_high = 0u;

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
    MODER(GPIOB) &= ~(3u << 26); /* PB13 left nFAULT input */
    PUPDR(GPIOB) &= ~(3u << 26); /* external R12 pullup */
    RCC_APBENR2 |= 1u; /* SYSCFG clock */
    (void)RCC_APBENR2;
    SYSCFG_CFGR1 |= (1u << 9) | (1u << 10); /* UCPD1/2_STROBE */
    /* PA13/PA14 remain untouched. VREFBUF stays disabled at reset default.
     * No PLL/external crystal: reset HSI16 clock; SysTick polled, no IRQs. */
    /* Left encoder: PA0/PA1 AF2 -> TIM2 CH1/CH2. No internal pulls:
     * external R38/R39 supply pullups, R42/R43 series protection. */
    REG32(GPIOA + 0x20u) = (REG32(GPIOA + 0x20u) & ~0xFFu) | 0x22u;
    PUPDR(GPIOA) &= ~0x0Fu;
    MODER(GPIOA) = (MODER(GPIOA) & ~0x0Fu) | 0x0Au;
    RCC_APBENR1 |= 1u;
    (void)RCC_APBENR1;
    TIM2REG(0x00u) = 0u; /* CR1: stopped, CKD=0 */
    TIM2REG(0x0Cu) = 0u; /* DIER: no interrupts or DMA */
    TIM2REG(0x20u) = 0u; /* CCER disabled while configuring */
    TIM2REG(0x28u) = 0u; /* PSC=0 */
    TIM2REG(0x2Cu) = 0xFFFFFFFFu; /* 32-bit ARR */
    TIM2REG(0x18u) = 0x5151u; /* CCMR1: TI1/TI2 direct, IC1F=IC2F=5 */
    TIM2REG(0x08u) = 3u; /* SMCR SMS=3: quadrature both inputs */
    TIM2REG(0x14u) = 1u; /* EGR UG load prescaler */
    TIM2REG(0x10u) = 0u; /* SR clear */
    TIM2REG(0x24u) = 0u; /* CNT initial zero */
    TIM2REG(0x20u) = 0x11u; /* CCER CC1E/CC2E, non-inverted */
    TIM2REG(0x00u) = 1u; /* CR1 CEN */
    SYST_CSR = 0u;
    SYST_RVR = 16000u - 1u;
    SYST_CVR = 0u;
    SYST_CSR = 5u; /* ENABLE | CLKSOURCE; TICKINT disabled */
    status.magic = 0x4D4F5044u;
    uint32_t wake_started = 0u;
    for (;;) {
        status.nfault_high = (REG32(GPIOB + 0x10u) >> 13) & 1u;
        uint32_t active = (status.state == 2u || status.state == 3u);
        if (active) {
            status.elapsed_ms = status.tick_ms - wake_started;
            if (status.elapsed_ms >= 20005u) {
                BSRR(GPIOA) = 0x0700u << 16; /* EN low before direction/sleep */
                BSRR(GPIOD) = 0x0003u << 16;
                BSRR(GPIOC) = 1u << 24;
                status.state = 4u;
            } else if (status.elapsed_ms >= 5u) {
                if (!status.nfault_high) {
                    BSRR(GPIOA) = 0x0700u << 16;
                    BSRR(GPIOD) = 0x0003u << 16;
                    BSRR(GPIOC) = 1u << 24;
                    status.fault_code = 3u;
                    status.state = 5u;
                } else if (status.state == 2u) {
                    /* Deliberate full-static UNLOADED drive, never attach a motor. */
                    BSRR(GPIOA) = 1u << 8;
                    status.state = 3u;
                }
            }
        }
        active = (status.state == 2u || status.state == 3u);
        uint32_t expected_en = status.state == 3u ? 0x0100u : 0u;
        uint32_t expected_ph = active ? status.selected_ph : 0u;
        uint32_t bad = ((ODR(GPIOA) & 0x0700u) ^ expected_en)
                     | (ODR(GPIOC) & 0x1E03u)
                     | ((ODR(GPIOD) & 0x0003u) ^ expected_ph)
                     | ((ODR(GPIOC) & 0x0100u) ^ (active ? 0x0100u : 0u));
        status.outputs_ok = bad == 0u;
        if (bad) {
            BSRR(GPIOA) = 0x0700u << 16;
            BSRR(GPIOD) = 0x0003u << 16;
            BSRR(GPIOC) = 0x1F03u << 16;
            status.fault_code = 2u;
            status.state = 5u;
        }
        /* Command intentionally remains unchanged for GUI readback verification.
         * State and wake_count prevent re-triggering until reset. */
        uint32_t command = status.command;
        if (status.state == 1u && command) {
            if ((command == 1u || command == 2u) && status.fault_code == 0u
                    && status.wake_count == 0u) {
                BSRR(GPIOA) = 0x0700u << 16;
                BSRR(GPIOD) = 0x0003u << 16;
                status.selected_ph = command - 1u;
                if (status.selected_ph) BSRR(GPIOD) = 1u;
                wake_started = status.tick_ms;
                status.elapsed_ms = 0u;
                status.wake_count = 1u;
                status.state = 2u;
                BSRR(GPIOC) = 1u << 8;
            } else status.command = 0u;
        }
        uint32_t count = TIM2REG(0x24u);
        if (count != status.encoder_count) ++status.count_changes;
        status.encoder_count = count;
        status.encoder_ab = REG32(GPIOA + 0x10u) & 3u;
        status.tim2_cr1 = TIM2REG(0x00u);
        status.en_high = (ODR(GPIOA) >> 8) & 1u;
        status.ph_high = ODR(GPIOD) & 1u;
        if (SYST_CSR & (1u << 16)) ++status.tick_ms;
    }
}
