/* Mopbot custom STM32G071RBT6 board ONLY. No motor/pump operation.
 * Register definitions checked against ST cmsis-device-g0 stm32g071xx.h.
 * No vendor source linked; no HAL, bootloader, option-byte or flash writes.
 */
#include <stdint.h>
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define RCC_IOPENR REG32(0x40021034u)
#define RCC_APBENR2 REG32(0x40021040u)
#define SYSCFG_CFGR1 REG32(0x40010000u)
#define GPIOA 0x50000000u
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
    uint32_t magic;       /* +0: 0x4D4F5042 when initialized */
    uint32_t tick_ms;     /* +4: increments while running; wraps after ~49 days */
    uint32_t fault_code;  /* +8: 0 normally; 1 unexpected exception; 2 ODR fault */
    uint32_t outputs_ok; /* +12: 1 when selected output latches are all low */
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
    status.fault_code = 1u;
    /* No handler enables drivers; reset is required after an exception. */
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

    RCC_IOPENR |= (1u << 0) | (1u << 2) | (1u << 3);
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
    RCC_APBENR2 |= 1u; /* SYSCFG clock */
    (void)RCC_APBENR2;
    SYSCFG_CFGR1 |= (1u << 9) | (1u << 10); /* UCPD1/2_STROBE */
    /* PA13/PA14 remain untouched. VREFBUF stays disabled at reset default.
     * No PLL/external crystal: reset HSI16 clock; SysTick polled, no IRQs. */
    SYST_CSR = 0u;
    SYST_RVR = 16000u - 1u;
    SYST_CVR = 0u;
    SYST_CSR = 5u; /* ENABLE | CLKSOURCE; TICKINT disabled */
    status.magic = 0x4D4F5042u;
    for (;;) {
        uint32_t bad = (ODR(GPIOA) & 0x0700u)
                     | (ODR(GPIOC) & 0x1F03u)
                     | (ODR(GPIOD) & 0x0003u);
        status.outputs_ok = (bad == 0u);
        if (bad) {
            BSRR(GPIOC) = 0x1F03u << 16;
            BSRR(GPIOA) = 0x0700u << 16;
            BSRR(GPIOD) = 0x0003u << 16;
            status.fault_code = 2u;
        }
        if (SYST_CSR & (1u << 16)) ++status.tick_ms;
    }
}
