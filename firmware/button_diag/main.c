/* Mopbot button diagnostic: J15 left bumper (PC2), J16 right bumper (PC3), J17 start/pause (PD9).
   STM32G071RBT6, J4 transmit only, 115200 8N1. Inputs are active low with the board's own
   10k pull-ups and 1k/100nF filters, so no internal pulls are used.
   No motion: driver sleep, PWM, DIR, cliff emitters, IMU power and ToF XSHUT are held low. */
#include <stdint.h>

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define A 0x50000000u
#define B 0x50000400u
#define C 0x50000800u
#define D 0x50000C00u
#define IDR(p) REG((p)+0x10)
#define BS(p) REG((p)+0x18)
#define UART(o) REG(0x40004400u+(o))

#define DEBOUNCE_MS 20u
#define PASS_PRESSES 3u
#define STUCK_MS 10000u
#define TOGETHER_MS 100u

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
void SysTick_Handler(void);

__attribute__((section(".isr_vector"), used)) const uintptr_t vectors[48] = {
    [0]=(uintptr_t)&_estack, [1]=(uintptr_t)Reset_Handler,
    [2 ... 14]=(uintptr_t)Default_Handler, [15]=(uintptr_t)SysTick_Handler,
    [16 ... 47]=(uintptr_t)Default_Handler
};

/* Fixed at 0x20000000 so SWD can check the CPU when the UART is silent. */
__attribute__((section(".status"), used)) volatile struct {
    uint32_t magic, ms, tx_bytes, tx_timeouts, fault, raw, presses[3];
} status;

static unsigned polled;
static void poll_tick(void) { if (polled && (REG(0xE000E010u)&(1u<<16))) ++status.ms; }
static uint32_t ms(void) { poll_tick(); return status.ms; }
void SysTick_Handler(void) { ++status.ms; }

/* ---------- UART ---------- */
static void putc_uart(char c) {
    uint32_t n=20000;   /* loop-bounded, also safe inside a fault */
    poll_tick();
    while (!(UART(0x1C)&(1u<<7))) if (!--n) { ++status.tx_timeouts; return; }
    UART(0x28)=(uint8_t)c;
    ++status.tx_bytes;
}
static void put(const char *s) { while (*s) putc_uart(*s++); }
static void line(const char *s) { put(s); put("\r\n"); }
static void num(uint32_t v) {
    char d[10];
    unsigned n=0;
    do { d[n++]=(char)('0'+v%10u); v/=10u; } while (v);
    while (n) putc_uart(d[--n]);
}
static void kv(const char *key, uint32_t v) { put(key); num(v); }
static void hex8(const char *key, uint32_t v) {
    put(key);
    for (int i=28; i>=0; i-=4) putc_uart("0123456789ABCDEF"[(v>>i)&15u]);
}
static void stamp(uint32_t t) { /* t=12.345s */
    kv("t=",t/1000u); putc_uart('.');
    putc_uart((char)('0'+t/100u%10u)); putc_uart((char)('0'+t/10u%10u)); putc_uart((char)('0'+t%10u));
    putc_uart('s');
}

/* ---------- GPIO ---------- */
static void pin_mode(unsigned port, unsigned pin, unsigned mode, unsigned od) {
    REG(port+4)=(REG(port+4)&~(1u<<pin))|(od<<pin);
    REG(port)=(REG(port)&~(3u<<(2*pin)))|(mode<<(2*pin));
}
static void pull(unsigned port, unsigned pin, unsigned p) {
    REG(port+0x0C)=(REG(port+0x0C)&~(3u<<(2*pin)))|(p<<(2*pin));
}
static void output_low(unsigned port, unsigned pin, unsigned od) {
    BS(port)=1u<<(pin+16);
    pull(port,pin,0);
    pin_mode(port,pin,1,od);
}
static void outputs_off(void) {
    output_low(C,8,0);                                  /* shared driver nSLEEP */
    for (unsigned p=8; p<=10; ++p) output_low(A,p,0);   /* PWM */
    output_low(D,0,0); output_low(D,1,0);               /* DIR */
    output_low(C,0,0); output_low(C,1,0);               /* cliff emitters */
    output_low(C,12,0);                                 /* IMU power */
    for (unsigned p=9; p<=11; ++p) output_low(C,p,1);   /* ToF XSHUT, open drain */
}

static const unsigned port[3]={C,C,D}, pin[3]={2,3,9};
static const char *const name[3]={"LEFT bumper (J15)","RIGHT bumper (J16)","START/PAUSE (J17)"};
static const char *const tag[3]={"LEFT","RIGHT","START"};
static const char *const where[3]={"PC2/U2-15 via R36","PC3/U2-16 via R37","PD9/U2-41 via R50, TP10"};

static void hardware_init(void) {
    REG(0x40021034u)|=15u; /* GPIO A-D */
    (void)REG(0x40021034u);
    outputs_off();
    REG(0x40021040u)|=1u;                 /* SYSCFG */
    REG(0x40010000u)|=(1u<<9)|(1u<<10);   /* UCPD dead-battery pulls off */
    REG(0x4002103Cu)|=(1u<<17);           /* USART2 */
    (void)REG(0x4002103Cu);
    UART(0)=0;
    UART(0x0C)=139;                       /* 16 MHz / 115200 */
    REG(D+0x20)=(REG(D+0x20)&~(15u<<20)); /* PD5 AF0 */
    pull(D,5,0); pin_mode(D,5,2,0);
    UART(0)=1u|(1u<<3);                   /* UE, TE */
    for (unsigned i=0; i<3; ++i) { pull(port[i],pin[i],0); pin_mode(port[i],pin[i],0,0); }
    REG(0xE000E014u)=15999;
    REG(0xE000E018u)=0;
    REG(0xE000E010u)=7;
}

void Default_Handler(void) {
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    outputs_off();
    status.fault=ipsr&63u;
    for (;;) {
        kv("\r\nCPU FAULT, exception ",ipsr&63u);
        line(". Outputs off. Press SW1 to restart.");
        for (uint32_t i=0; i<3000000u; ++i) __asm volatile("nop");
    }
}

/* ---------- Buttons ---------- */
static struct button {
    uint8_t raw, stable, armed, stuck_told;
    uint32_t changed, down_at, held, presses, releases, edges, glitches, last_press;
} b[3];

static unsigned raw_level(unsigned i) { return (IDR(port[i])>>pin[i])&1u; }
static unsigned raw_mask(void) { return raw_level(0)|raw_level(1)<<1|raw_level(2)<<2; }

static void state(unsigned i) {
    struct button *k=&b[i];
    put(tag[i]);
    if (!k->armed) put(" HELD SINCE POWER-ON");
    else if (!k->stable) { put(" DOWN "); num((ms()-k->down_at)/1000u); put("s"); }
    else put(" up");
    kv(" presses ",k->presses); kv(" releases ",k->releases);
    kv(" glitches ",k->glitches);
}

static void verdict(unsigned i) {
    struct button *k=&b[i];
    put("  "); put(name[i]); put(": ");
    if (!k->armed) line("HELD SINCE POWER-ON - release it. If it never releases, pin 1 is shorted to GND.");
    else if (!k->presses) { kv("not pressed yet (press it ",PASS_PRESSES); line(" times)"); }
    else if (k->presses<PASS_PRESSES || !k->stable) {
        kv("working, ",k->presses); kv(" of ",PASS_PRESSES); line(" presses done");
    } else if (k->glitches) {
        kv("PASS with ",k->glitches); line(" glitches - wiggle-check the wiring");
    } else { kv("PASS (",k->presses); line(" clean press/release cycles)"); }
}

static void banner(void) {
    line("");
    line("=== MOPBOT BUTTON DIAG v1, 115200 8N1, TX only, motors/pump off ===");
    line("J15 LEFT bumper, J16 RIGHT bumper, J17 START/PAUSE. Pin 1 = signal (to switch), pin 2 = GND.");
    kv("Debounce ",DEBOUNCE_MS); kv(" ms. PASS = ",PASS_PRESSES); line(" clean presses each. Pressing starts nothing.");
}

static void checklist(void) {
    line("--- checklist (repeats every 15 s, NOT a restart) ---");
    for (unsigned i=0; i<3; ++i) verdict(i);
}

static void sample(uint32_t now) {
    for (unsigned i=0; i<3; ++i) {
        struct button *k=&b[i];
        unsigned r=raw_level(i);
        if (r!=k->raw) { k->raw=(uint8_t)r; k->changed=now; ++k->edges; continue; }
        if (now-k->changed<DEBOUNCE_MS) continue;
        if (r==k->stable) {
            /* Settled back without a debounced change: a short dip or spike. */
            if (k->edges>=2) {
                ++k->glitches;
                stamp(now); put(" "); put(name[i]); kv(" GLITCH: ",k->edges);
                line(" raw edges shorter than the debounce. Loose wire or contact bounce?");
            }
            k->edges=0;
            if (k->armed && !k->stable && !k->stuck_told && now-k->down_at>=STUCK_MS) {
                k->stuck_told=1;
                stamp(now); put(" "); put(name[i]);
                line(" held for 10 s. If not being pressed: stuck switch or pin 1 shorted to GND.");
            }
            continue;
        }
        k->stable=(uint8_t)r; k->edges=0;
        if (!k->armed) {
            if (r) { k->armed=1; stamp(now); put(" "); put(name[i]); line(" released, now armed"); }
            continue;
        }
        stamp(now); put(" "); put(name[i]);
        if (!r) {
            k->down_at=now; k->stuck_told=0; ++k->presses; status.presses[i]=k->presses;
            kv(" PRESSED   #",k->presses);
            for (unsigned j=0; j<3; ++j)
                if (j!=i && b[j].presses && now-b[j].last_press<TOGETHER_MS) {
                    put("  <- "); put(tag[j]); kv(" was pressed ",now-b[j].last_press);
                    put(" ms ago: both pressed, or crossed/shorted wires");
                }
            k->last_press=now;
            line("");
        } else {
            k->held=now-k->down_at; ++k->releases;
            kv(" released  #",k->releases); kv("  held ",k->held); line(" ms");
            if (k->presses==PASS_PRESSES) verdict(i);
        }
    }
    status.raw=raw_mask();
}

/* Timer start with checks, as in tof_diag: falls back to polling if interrupts never arrive. */
static unsigned ticking(void) {
    uint32_t start=status.ms;
    for (uint32_t i=0; i<200000u; ++i) if (status.ms-start>=3) return 1;
    return 0;
}
static void timer_start(void) {
    for (uint32_t i=0; i<20000u && !(UART(0x1C)&(1u<<6)); ++i) __asm volatile("nop");
    REG(0xE000ED08u)=0x08000000u;
    __asm volatile("dsb"); __asm volatile("isb"); __asm volatile("cpsie i");
    if (ticking()) { line("Timer OK (interrupt)"); return; }
    __asm volatile("cpsid i");
    hex8("TIMER INTERRUPT NOT ARRIVING: csr=",REG(0xE000E010u)); line("");
    REG(0xE000E010u)=5;
    polled=1;
    uint32_t start=status.ms;
    for (uint32_t i=0; i<200000u && ms()-start<3; ++i) {}
    line(status.ms-start>=3?"Using polled timer instead":"TIMER NOT COUNTING AT ALL");
}

void Reset_Handler(void) {
    __asm volatile("cpsid i");
    uint32_t *src=&_sidata;
    for (uint32_t *d=&_sdata; d<&_edata;) *d++=*src++;
    for (uint32_t *d=&_sbss; d<&_ebss;) *d++=0;
    hardware_init();
    status.magic=0x4D4F5442u;
    banner();
    put("Reset flags: ");
    uint32_t csr=REG(0x40021060u);
    REG(0x40021060u)=csr|(1u<<23);
    if (csr&(1u<<27)) put("POWER ");
    if (csr&(1u<<28)) put("SOFTWARE ");
    if (csr&(1u<<29)) put("IWDG ");
    if (csr&(1u<<30)) put("WWDG ");
    if (csr&(1u<<26)) put("NRST_PIN ");
    line("");
    timer_start();
    uint32_t t0=ms();
    while (ms()-t0<30u) {} /* let the 1k/100nF filters settle */
    line("Inputs at power-on (1 = released, 0 = pressed or shorted to GND):");
    for (unsigned i=0; i<3; ++i) {
        struct button *k=&b[i];
        k->raw=k->stable=(uint8_t)raw_level(i);
        k->armed=k->stable; k->changed=ms();
        put("  "); put(name[i]); put(" "); put(where[i]); kv(": ",k->raw);
        line(k->raw?"  released (expected)":"  LOW - held, or pin 1 shorted to GND");
    }
    line("Unplugged switches also read 1. Press each button 3 times.");
    uint32_t last=ms(), last_status=last, last_check=last;
    for (;;) {
        uint32_t now=ms();
        if (now==last) continue;
        last=now;
        sample(now);
        if (now-last_status>=2000u) {
            last_status=now;
            stamp(now);
            for (unsigned i=0; i<3; ++i) { put(" | "); state(i); }
            kv(" | raw L",raw_level(0)); kv(" R",raw_level(1)); kv(" S",raw_level(2));
            line("");
        }
        if (now-last_check>=15000u) { last_check=now; checklist(); }
    }
}
