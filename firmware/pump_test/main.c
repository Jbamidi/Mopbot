/* Mopbot pump test. STM32G071RBT6, J4 transmit only, 115200 8N1.
   Press START/PAUSE (J17): pump runs 30 %, 60 %, 100 % for 3 s each, then stops and sleeps.
   Press START or either bumper while running to stop at once.
   DRV8876 U7: EN = TIM1 CH3 PA10 at 20 kHz, PH hardwired (one direction only),
   nFAULT = PD8, IPROPI -> R32 2.2k -> R48 1k -> PC5 (ADC ch18).
   Shared nSLEEP PC8 also wakes the wheel drivers U5/U6; their EN pins PA8/PA9 stay GPIO low. */
#include <stdint.h>

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define A 0x50000000u
#define B 0x50000400u
#define C 0x50000800u
#define D 0x50000C00u
#define IDR(p) REG((p)+0x10)
#define BS(p) REG((p)+0x18)
#define UART(o) REG(0x40004400u+(o))
#define TIM1(o) REG(0x40012C00u+(o))
#define ADC(o) REG(0x40012400u+(o))
#define IWDG(o) REG(0x40003000u+(o))

/* ---- Test settings ---- */
#define RAMP_MS 300u
#define LEVEL_MS 3000u
#define VIN_MIN_MV 10500u
#define CURRENT_MAX_MA 600u   /* stop if IPROPI stays above this for 50 ms */
#define OPEN_MA 15u           /* below this at >= 60 % duty: nothing connected? */
#define COOLDOWN_MS 2000u
#define REF_MV 3370u
static const unsigned levels[3]={300,600,1000}; /* duty per mille */

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
void SysTick_Handler(void);

__attribute__((section(".isr_vector"), used)) const uintptr_t vectors[48] = {
    [0]=(uintptr_t)&_estack, [1]=(uintptr_t)Reset_Handler,
    [2 ... 14]=(uintptr_t)Default_Handler, [15]=(uintptr_t)SysTick_Handler,
    [16 ... 47]=(uintptr_t)Default_Handler
};

/* 0x20000000 for SWD: magic, ms, tx bytes, tx timeouts, fault, state, level, runs, pump mA, vin mV, reason */
__attribute__((section(".status"), used)) volatile struct {
    uint32_t magic, ms, tx_bytes, tx_timeouts, fault, state, level, runs, pump_ma, vin_mv, reason;
} status;

static unsigned polled;
static void poll_tick(void) { if (polled && (REG(0xE000E010u)&(1u<<16))) ++status.ms; }
static uint32_t ms(void) { poll_tick(); return status.ms; }
void SysTick_Handler(void) { ++status.ms; }

/* ---------- UART ---------- */
static void putc_uart(char c) {
    uint32_t n=20000;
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
static void volts(const char *key, uint32_t mv) {
    put(key); num(mv/1000u); putc_uart('.');
    putc_uart((char)('0'+mv/100u%10u)); putc_uart((char)('0'+mv/10u%10u)); putc_uart('V');
}
static void hex8(const char *key, uint32_t v) {
    put(key);
    for (int i=28; i>=0; i-=4) putc_uart("0123456789ABCDEF"[(v>>i)&15u]);
}
static void stamp(uint32_t t) {
    kv("t=",t/1000u); putc_uart('.');
    putc_uart((char)('0'+t/100u%10u)); putc_uart((char)('0'+t/10u%10u)); putc_uart('s');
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
static void alternate(unsigned port, unsigned pin, unsigned af) {
    unsigned shift=4*(pin%8), afr=port+0x20+4*(pin/8);
    REG(afr)=(REG(afr)&~(15u<<shift))|(af<<shift);
    pull(port,pin,0);
    pin_mode(port,pin,2,0);
}
static void input(unsigned port, unsigned pin) { pull(port,pin,0); pin_mode(port,pin,0,0); }
static unsigned level(unsigned port, unsigned pin) { return (IDR(port)>>pin)&1u; }

/* Sleep first, then zero duty, then EN pin back to GPIO low. Safe from any context. */
static void stop_drive(void) {
    BS(C)=1u<<(8+16);
    TIM1(0x3C)=0;
    BS(A)=0x0700u<<16;
    output_low(A,10,0);
}

static void outputs_off(void) {
    stop_drive();
    output_low(C,8,0);                                  /* shared nSLEEP */
    output_low(A,8,0); output_low(A,9,0);               /* wheel EN */
    output_low(D,0,0); output_low(D,1,0);               /* wheel PH */
    output_low(C,0,0); output_low(C,1,0);               /* cliff emitters */
    output_low(C,12,0);                                 /* IMU power */
    for (unsigned p=9; p<=11; ++p) output_low(C,p,1);   /* ToF XSHUT */
}

void Default_Handler(void) {
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    stop_drive();
    status.fault=ipsr&63u;
    for (;;) {
        kv("\r\nCPU FAULT, exception ",ipsr&63u);
        line(". Pump asleep. Watchdog will reset the board.");
        for (uint32_t i=0; i<3000000u; ++i) __asm volatile("nop");
    }
}

static void hardware_init(void) {
    REG(0x40021034u)|=15u;
    (void)REG(0x40021034u);
    outputs_off();
    REG(0x40021040u)|=1u|(1u<<11)|(1u<<20);  /* SYSCFG, TIM1, ADC */
    REG(0x40010000u)|=(1u<<9)|(1u<<10);
    REG(0x4002103Cu)|=(1u<<17)|(1u<<27);     /* USART2, DBG */
    (void)REG(0x4002103Cu);
    UART(0)=0;
    UART(0x0C)=139;
    alternate(D,5,0);
    UART(0)=1u|(1u<<3);
    input(C,2); input(C,3); input(D,9);      /* bumpers, START */
    input(D,8);                              /* pump nFAULT, R28 pull-up */
    pin_mode(C,5,3,0); pin_mode(B,12,3,0);   /* analog: pump IPROPI, VIN */
    /* TIM1 20 kHz, CH3 PWM1, zero duty, MOE on. PA10 stays GPIO low until a run. */
    TIM1(0)=0; TIM1(0x44)=0; TIM1(0x28)=0; TIM1(0x2C)=799;
    TIM1(0x1C)=0x68; TIM1(0x3C)=0; TIM1(0x20)=0x100;
    TIM1(0x14)=1; TIM1(0)=0x81; TIM1(0x44)=1u<<15;
    REG(0xE000E014u)=15999;
    REG(0xE000E018u)=0;
    REG(0xE000E010u)=7;
}

static void watchdog_start(void) {
    REG(0x40015808u)&=~(1u<<12);
    REG(0x4001580Cu)&=~(1u<<11);
    IWDG(0)=0xCCCC; IWDG(0)=0x5555; IWDG(4)=3; IWDG(8)=999;
    for (uint32_t i=0; i<100000u && (IWDG(0x0C)&7u); ++i) {}
    IWDG(0)=0xAAAA;
}
static void kick(void) { IWDG(0)=0xAAAA; }

/* ---------- ADC: ch16 VIN/11 (PB12), ch18 pump IPROPI (PC5) ---------- */
static unsigned adc_ok;
static uint32_t pump_ma, vin_mv;
static int adc_wait(uint32_t bits, unsigned high) {
    uint32_t t=ms();
    while (((ADC(0)&bits)!=0)!=high) if (ms()-t>3) return 0;
    return 1;
}
static int adc_init(void) {
    ADC(4)=0; ADC(0x0C)=0; ADC(0x10)=2u<<30; ADC(0x14)=7;
    ADC(8)=1u<<28;
    uint32_t t=ms(); while (ms()-t<2) {}
    ADC(8)|=1u<<31;
    t=ms(); while (ADC(8)&(1u<<31)) if (ms()-t>20) return 0;
    ADC(0)=1; ADC(8)|=1;
    if (!adc_wait(1,1)) return 0;
    ADC(0)=1u<<13;
    ADC(0x28)=(1u<<16)|(1u<<18);
    return adc_wait(1u<<13,1);
}
static void adc_sample(void) {
    uint32_t v[2];
    if (!adc_ok) return;
    ADC(0)=0x1C; ADC(8)|=4;
    for (unsigned i=0; i<2; ++i) {
        if (!adc_wait(4,1)) { adc_ok=0; return; }
        v[i]=ADC(0x40)&4095u;
    }
    vin_mv=v[0]*REF_MV/4095u*11u;            /* R2 100k / R3 10k */
    pump_ma=v[1]*REF_MV/4095u*1000u/2200u;   /* DRV8876 1000 uA/A into R32 2.2k */
    status.vin_mv=vin_mv; status.pump_ma=pump_ma;
}

/* ---------- Buttons (debounced 20 ms) ---------- */
static unsigned btn_raw, btn_stable, btn_armed;
static uint32_t btn_since[3];
static unsigned buttons_low(void) { return (~IDR(C)>>2&3u)|((~IDR(D)>>9&1u)<<2); }
static unsigned buttons(uint32_t now) {
    unsigned r=buttons_low(), pressed=0;
    for (unsigned i=0; i<3; ++i) {
        unsigned bit=1u<<i;
        if ((r^btn_raw)&bit) { btn_raw^=bit; btn_since[i]=now; continue; }
        if (now-btn_since[i]<20u || ((r^btn_stable)&bit)==0) continue;
        btn_stable^=bit;
        if (r&bit) { if (btn_armed&bit) pressed|=bit; }
        else btn_armed|=bit;
    }
    return pressed;
}

/* ---------- Pump ---------- */
enum { IDLE=1, RUNNING, STOPPED };
static const char *const reason_text[]={
    "", "COMPLETE", "START pressed", "bumper pressed", "nFAULT low (driver fault)",
    "input voltage sagged (supply in CC?)", "over current", "ADC not working"
};
static unsigned lvl, duty_now, low_vin, high_i, just_stopped, open_warned;
static uint32_t level_at, wake_at;
static uint32_t peak_ma, min_vin, sum_ma, n_ma;

static void set_duty(unsigned permille) {
    duty_now=permille;
    TIM1(0x3C)=permille*800u/1000u;  /* 1000 -> 800 = always high */
}

static void begin_level(uint32_t now) {
    level_at=now; peak_ma=0; min_vin=vin_mv; sum_ma=n_ma=0;
    status.level=lvl+1;
    line("");
    stamp(now); kv(" >>> LEVEL ",lvl+1); kv("/3: ",levels[lvl]/10u); line("% duty");
}

static void level_summary(void) {
    kv("    ",levels[lvl]/10u); kv("% done: average I ",n_ma?sum_ma/n_ma:0);
    kv(" mA, peak ",peak_ma); volts(" mA, min VIN ",min_vin); line("");
}

static void stop(uint32_t now, unsigned why) {
    stop_drive();
    duty_now=0;
    status.reason=why;
    status.state=STOPPED;
    just_stopped=1;
    line("");
    stamp(now);
    if (why==1) line(" PUMP TEST COMPLETE. Pump asleep.");
    else { put(" *** STOPPED: "); put(reason_text[why]); line(". Pump asleep. ***"); }
    line("    Press START again to rerun (after 2 s).");
}

static void report(uint32_t now) {
    stamp(now); kv(" PUMP duty ",duty_now/10u); kv("% | I ",pump_ma);
    kv(" mA | nFAULT ",level(D,8)); volts(" | VIN ",vin_mv); line("");
}

static void idle_report(uint32_t now) {
    stamp(now);
    put(status.state==STOPPED?" stopped":" ready");
    kv(" | I ",pump_ma); kv(" mA | nFAULT ",level(D,8)); volts(" | VIN ",vin_mv);
    kv(" | buttons L",level(C,2)); kv(" R",level(C,3)); kv(" S",level(D,9));
    line(status.state==IDLE?"  (press START)":"");
}

static void banner(void) {
    line("");
    line("=== MOPBOT PUMP TEST v1, 115200 8N1, TX only ===");
    line("Press START (J17): pump 30 %, 60 %, 100 % for 3 s each. START or a bumper stops at once.");
    volts("Auto stop: VIN < ",VIN_MIN_MV); kv(", pump current > ",CURRENT_MAX_MA);
    line(" mA, nFAULT low. One direction only (PH hardwired).");
    line("Wheel motors unplugged. Tubing outlet into a container if water is used.");
}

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

/* One 10 ms control tick while running. */
static void control(uint32_t now) {
    uint32_t in=now-level_at, target=levels[lvl], from=lvl?levels[lvl-1]:0;
    if (vin_mv<min_vin) min_vin=vin_mv;
    if (pump_ma>peak_ma) peak_ma=pump_ma;
    if (in>=RAMP_MS) { sum_ma+=pump_ma; ++n_ma; }
    if (now-wake_at>=5u && !level(D,8)) { stop(now,4); return; }
    low_vin=vin_mv<VIN_MIN_MV ? low_vin+1 : 0;
    if (low_vin>=3) { stop(now,5); return; }
    high_i=pump_ma>CURRENT_MAX_MA ? high_i+1 : 0;
    if (high_i>=5) { stop(now,6); return; }
    if (!adc_ok) { stop(now,7); return; }
    set_duty(in>=RAMP_MS ? target : from+(target-from)*in/RAMP_MS);
    if (!open_warned && target>=600u && in>=RAMP_MS+500u && n_ma && sum_ma/n_ma<OPEN_MA) {
        open_warned=1;
        stamp(now); line(" WARNING: almost no pump current. Pump not connected, open wire, or J7 loose?");
    }
    if (in>=RAMP_MS+LEVEL_MS) {
        level_summary();
        if (lvl==2) { stop(now,1); return; }
        ++lvl; begin_level(now);
    }
}

static void start_run(uint32_t now) {
    line("");
    stamp(now); kv(" START pressed: run #",++status.runs); line("");
    lvl=0; low_vin=high_i=open_warned=0;
    TIM1(0x3C)=0;
    alternate(A,10,2);
    begin_level(now);
    BS(C)=1u<<8;
    wake_at=now;
    status.state=RUNNING;
}

void Reset_Handler(void) {
    __asm volatile("cpsid i");
    uint32_t *src=&_sidata;
    for (uint32_t *d=&_sdata; d<&_edata;) *d++=*src++;
    for (uint32_t *d=&_sbss; d<&_ebss;) *d++=0;
    hardware_init();
    status.magic=0x4D4F5050u;
    status.state=IDLE;
    banner();
    put("Reset flags: ");
    uint32_t csr=REG(0x40021060u);
    REG(0x40021060u)=csr|(1u<<23);
    if (csr&(1u<<27)) put("POWER ");
    if (csr&(1u<<28)) put("SOFTWARE ");
    if (csr&(1u<<29)) put("IWDG (watchdog reset: the program stalled) ");
    if (csr&(1u<<30)) put("WWDG ");
    if (csr&(1u<<26)) put("NRST_PIN ");
    line("");
    timer_start();
    watchdog_start();
    adc_ok=(unsigned)adc_init();
    line(adc_ok?"ADC OK":"ADC FAILED - runs are blocked");
    adc_sample();
    btn_raw=btn_stable=buttons_low(); btn_armed=~btn_stable&7u;
    for (unsigned i=0; i<3; ++i) btn_since[i]=ms();
    volts("VIN ",vin_mv); kv("  pump I ",pump_ma); kv(" mA  nFAULT ",level(D,8));
    kv("  buttons L",level(C,2)); kv(" R",level(C,3)); kv(" S",level(D,9));
    line(btn_stable?"  (a button is held: release it)":"");
    uint32_t last=ms(), last_adc=last, last_print=last, stopped_at=last-COOLDOWN_MS;
    for (;;) {
        uint32_t now=ms();
        if (now==last) continue;
        last=now;
        kick();
        unsigned pressed=buttons(now);
        if (now-last_adc>=10u) {
            last_adc=now;
            adc_sample();
            if (status.state==RUNNING) control(now);
        }
        if (status.state==RUNNING) {
            if (pressed&4u) stop(now,2);
            else if (pressed&3u) stop(now,3);
        } else if ((pressed&4u) && adc_ok) {
            if (now-stopped_at<COOLDOWN_MS) { stamp(now); line(" START ignored: wait 2 s after a stop"); }
            else start_run(now);
        }
        if (just_stopped) { just_stopped=0; stopped_at=now; last_print=now; }
        if (status.state==RUNNING) {
            if (now-last_print>=200u) { last_print=now; report(now); }
        } else if (now-last_print>=2000u) { last_print=now; idle_report(now); }
    }
}
