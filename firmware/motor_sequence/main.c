/* Mopbot wheel motor sequence test. STM32G071RBT6, J4 transmit only, 115200 8N1.
   Press START/PAUSE (J17): FORWARD, BACKWARD, RIGHT, LEFT, then stop and sleep.
   Press START or either bumper while running to stop at once.
   DRV8876 U5 (left) / U6 (right) in PH/EN mode: EN = TIM1 CH1 PA8 / CH2 PA9 at 20 kHz,
   PH = PD0 / PD1, shared nSLEEP = PC8 (also wakes pump driver U7, whose EN PA10 stays low).
   Direction (bench, 1 Dec 2026): J5/left motor runs opposite, so LEFT forward = PH LOW;
   right forward = PH high. Encoder counts are shown with forward wheel motion positive. */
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
#define TIM2(o) REG(0x40000000u+(o))
#define TIM3(o) REG(0x40000400u+(o))
#define ADC(o) REG(0x40012400u+(o))
#define IWDG(o) REG(0x40003000u+(o))

/* ---- Test settings ---- */
#define DUTY_PCT 25u          /* PWM duty while holding */
#define RAMP_UP_MS 300u
#define HOLD_MS 1500u
#define RAMP_DOWN_MS 200u
#define PAUSE_MS 700u         /* braked, between steps */
#define VIN_MIN_MV 10500u     /* stop if the input sags below this (CC or weak supply) */
#define CURRENT_MAX_MA 700u   /* stop if a driver's IPROPI reading stays above this */
#define STALL_COUNTS 20       /* fewer counts than this in STALL_MS while holding = stall/no encoder */
#define STALL_MS 400u
#define COOLDOWN_MS 2000u
#define REF_MV 3370u          /* VDDA = 3.3 V rail, about 3.37 V measured at TP6 */
/* Physical wiring signs, confirmed on the bench 1 Dec 2026. Same as mopbot_app config
   left/right_motor_sign and left/right_encoder_sign. */
#define LEFT_MOTOR_SIGN (-1)
#define RIGHT_MOTOR_SIGN 1
#define LEFT_ENCODER_SIGN (-1)
#define RIGHT_ENCODER_SIGN 1

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
void SysTick_Handler(void);

__attribute__((section(".isr_vector"), used)) const uintptr_t vectors[48] = {
    [0]=(uintptr_t)&_estack, [1]=(uintptr_t)Reset_Handler,
    [2 ... 14]=(uintptr_t)Default_Handler, [15]=(uintptr_t)SysTick_Handler,
    [16 ... 47]=(uintptr_t)Default_Handler
};

/* Fixed at 0x20000000 for SWD: magic, ms, tx bytes, tx timeouts, fault, state, step, runs,
   left count, right count, vin mV, stop reason. */
__attribute__((section(".status"), used)) volatile struct {
    uint32_t magic, ms, tx_bytes, tx_timeouts, fault, state, step, runs;
    int32_t left, right;
    uint32_t vin_mv, reason;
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
static void snum(int32_t v) { putc_uart(v<0?'-':'+'); num(v<0?(uint32_t)-v:(uint32_t)v); }
static void kv(const char *key, uint32_t v) { put(key); num(v); }
static void ks(const char *key, int32_t v) { put(key); snum(v); }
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

/* Sleep first, then zero both duties, then direction low. Safe from any context. */
static void stop_drive(void) {
    BS(C)=1u<<(8+16);
    TIM1(0x34)=0;
    TIM1(0x38)=0;
    BS(A)=0x0700u<<16;
    BS(D)=3u<<16;
}

static void outputs_off(void) {
    stop_drive();
    output_low(C,8,0);                                  /* shared nSLEEP */
    output_low(A,10,0);                                 /* pump EN */
    output_low(D,0,0); output_low(D,1,0);               /* PH */
    output_low(C,0,0); output_low(C,1,0);               /* cliff emitters */
    output_low(C,12,0);                                 /* IMU power */
    for (unsigned p=9; p<=11; ++p) output_low(C,p,1);   /* ToF XSHUT */
}

void Default_Handler(void) {
    uint32_t ipsr;
    __asm volatile("mrs %0, ipsr" : "=r"(ipsr));
    stop_drive();
    output_low(A,8,0); output_low(A,9,0);
    status.fault=ipsr&63u;
    for (;;) {
        kv("\r\nCPU FAULT, exception ",ipsr&63u);
        line(". Motors asleep. Watchdog will reset the board.");
        for (uint32_t i=0; i<3000000u; ++i) __asm volatile("nop");
    }
}

static void hardware_init(void) {
    REG(0x40021034u)|=15u; /* GPIO A-D */
    (void)REG(0x40021034u);
    output_low(A,8,0); output_low(A,9,0);
    outputs_off();
    REG(0x40021040u)|=1u|(1u<<11)|(1u<<20);  /* SYSCFG, TIM1, ADC */
    REG(0x40010000u)|=(1u<<9)|(1u<<10);      /* UCPD dead-battery pulls off */
    REG(0x4002103Cu)|=3u|(1u<<17)|(1u<<27);  /* TIM2, TIM3, USART2, DBG */
    (void)REG(0x4002103Cu);
    UART(0)=0;
    UART(0x0C)=139;
    alternate(D,5,0);
    UART(0)=1u|(1u<<3);
    input(C,2); input(C,3); input(D,9);      /* bumpers, START: board pull-ups */
    input(B,13); input(D,4);                 /* nFAULT left/right: R12/R21 pull-ups */
    pin_mode(A,5,3,0); pin_mode(B,12,3,0); pin_mode(C,4,3,0); /* analog */
    /* TIM1: 20 kHz, CH1/CH2 PWM1, zero duty, MOE on. EN pins stay GPIO low until a run. */
    TIM1(0)=0; TIM1(0x44)=0; TIM1(0x28)=0; TIM1(0x2C)=799;
    TIM1(0x18)=0x6868; TIM1(0x34)=0; TIM1(0x38)=0; TIM1(0x20)=0x11;
    TIM1(0x14)=1; TIM1(0)=0x81; TIM1(0x44)=1u<<15;
    /* Encoders: left PA0/PA1 TIM2 AF2 (32 bit), right PA6/PA7 TIM3 AF1 (16 bit). */
    alternate(A,0,2); alternate(A,1,2); alternate(A,6,1); alternate(A,7,1);
    TIM2(0)=0; TIM2(0x28)=0; TIM2(0x2C)=0xFFFFFFFFu; TIM2(0x18)=0x5151; TIM2(8)=3;
    TIM2(0x14)=1; TIM2(0x24)=0; TIM2(0x20)=0x11; TIM2(0)=1;
    TIM3(0)=0; TIM3(0x28)=0; TIM3(0x2C)=0xFFFF; TIM3(0x18)=0x5151; TIM3(8)=3;
    TIM3(0x14)=1; TIM3(0x24)=0; TIM3(0x20)=0x11; TIM3(0)=1;
    REG(0xE000E014u)=15999;
    REG(0xE000E018u)=0;
    REG(0xE000E010u)=7;
}

/* Independent watchdog about 1 s, refreshed by the main loop. A hang resets with motors asleep. */
static void watchdog_start(void) {
    REG(0x40015808u)&=~(1u<<12);  /* not frozen by debug */
    REG(0x4001580Cu)&=~(1u<<11);  /* TIM1 not frozen by debug */
    IWDG(0)=0xCCCC; IWDG(0)=0x5555; IWDG(4)=3; IWDG(8)=999;
    for (uint32_t i=0; i<100000u && (IWDG(0x0C)&7u); ++i) {}
    IWDG(0)=0xAAAA;
}
static void kick(void) { IWDG(0)=0xAAAA; }

/* ---------- ADC: ch5 left IPROPI (PA5), ch16 VIN/11 (PB12), ch17 right IPROPI (PC4) ---------- */
static unsigned adc_ok;
static uint32_t left_ma, right_ma, vin_mv;
static int adc_wait(uint32_t bits, unsigned high) {
    uint32_t t=ms();
    while (((ADC(0)&bits)!=0)!=high) if (ms()-t>3) return 0;
    return 1;
}
static int adc_init(void) {
    ADC(4)=0; ADC(0x0C)=0; ADC(0x10)=2u<<30; ADC(0x14)=7;
    ADC(8)=1u<<28;                       /* regulator on */
    uint32_t t=ms(); while (ms()-t<2) {}
    ADC(8)|=1u<<31;                      /* calibrate */
    t=ms(); while (ADC(8)&(1u<<31)) if (ms()-t>20) return 0;
    ADC(0)=1; ADC(8)|=1;
    if (!adc_wait(1,1)) return 0;
    ADC(0)=1u<<13;
    ADC(0x28)=(1u<<5)|(1u<<16)|(1u<<17);
    return adc_wait(1u<<13,1);
}
static void adc_sample(void) {
    uint32_t v[3];
    if (!adc_ok) return;
    ADC(0)=0x1C; ADC(8)|=4;
    for (unsigned i=0; i<3; ++i) {
        if (!adc_wait(4,1)) { adc_ok=0; return; }
        v[i]=ADC(0x40)&4095u;
    }
    left_ma=v[0]*REF_MV/4095u*1000u/1500u;   /* DRV8876 1000 uA/A into R18 1.5k */
    vin_mv=v[1]*REF_MV/4095u*11u;            /* R2 100k / R3 10k */
    right_ma=v[2]*REF_MV/4095u*1000u/1500u;
    status.vin_mv=vin_mv;
}

/* ---------- Buttons (debounced 20 ms) ---------- */
static unsigned btn_raw, btn_stable, btn_armed;
static uint32_t btn_since[3];
static unsigned buttons_low(void) { return (~IDR(C)>>2&3u)|((~IDR(D)>>9&1u)<<2); }
static unsigned buttons(uint32_t now) { /* returns newly pressed bits */
    unsigned r=buttons_low(), pressed=0;
    for (unsigned i=0; i<3; ++i) {
        unsigned bit=1u<<i;
        if ((r^btn_raw)&bit) { btn_raw^=bit; btn_since[i]=now; continue; }
        if (now-btn_since[i]<20u || ((r^btn_stable)&bit)==0) continue;
        btn_stable^=bit;
        if (r&bit) { if (btn_armed&bit) pressed|=bit; }
        else btn_armed|=bit; /* must be seen released before a press counts */
    }
    return pressed;
}

/* ---------- Motors ---------- */
struct step { const char *name; int8_t left, right; };
static const struct step steps[4]={
    {"FORWARD",1,1}, {"BACKWARD",-1,-1}, {"RIGHT",1,-1}, {"LEFT",-1,1}
};
enum { IDLE=1, WAKING, RUNNING, STOPPED };
enum { PH_SET, PH_UP, PH_HOLD, PH_DOWN, PH_PAUSE };
static const char *const phase_name[5]={"set","ramp","hold","ramp-down","brake"};
static const char *const reason_text[]={
    "", "COMPLETE", "START pressed", "bumper pressed", "nFAULT low (driver fault)",
    "input voltage sagged (supply in CC?)", "over current", "stall or no encoder counts",
    "ADC not working"
};

static unsigned phase, step_i, duty_now;
static uint32_t phase_at, wake_at;
static uint32_t enc_l0, enc_r0, stall_t;
static int32_t enc_l, enc_r, stall_l, stall_r, prev_l, prev_r, rate_l, rate_r;
static uint32_t peak_l, peak_r, min_vin;
static unsigned low_vin, high_l, high_r, just_stopped;

static void read_encoders(void) {
    enc_l=LEFT_ENCODER_SIGN*(int32_t)(TIM2(0x24)-enc_l0);
    enc_r+=RIGHT_ENCODER_SIGN*(int16_t)((TIM3(0x24)&0xFFFFu)-enc_r0);
    enc_r0=TIM3(0x24)&0xFFFFu;
    status.left=enc_l; status.right=enc_r;
}
static void set_duty(unsigned permille) {
    duty_now=permille;
    const struct step *s=&steps[step_i];
    TIM1(0x34)=s->left ? permille*800u/1000u : 0;
    TIM1(0x38)=s->right ? permille*800u/1000u : 0;
}
static void set_direction(void) {
    const struct step *s=&steps[step_i];
    TIM1(0x34)=0;
    TIM1(0x38)=0;
    BS(D)=(s->left*LEFT_MOTOR_SIGN>0?1u:1u<<16)|(s->right*RIGHT_MOTOR_SIGN>0?2u:2u<<16);
}

static void begin_step(uint32_t now) {
    set_direction();
    phase=PH_SET; phase_at=now;
    read_encoders();
    enc_l0=TIM2(0x24); enc_r0=TIM3(0x24)&0xFFFFu; enc_l=enc_r=0;
    prev_l=prev_r=rate_l=rate_r=0; stall_l=stall_r=0; stall_t=now;
    peak_l=peak_r=0; min_vin=vin_mv;
    status.step=step_i+1;
    line("");
    stamp(now); put(" >>> STEP "); num(step_i+1); put("/4 "); put(steps[step_i].name);
    put(": LEFT "); put(steps[step_i].left>0?"forward":"backward");
    kv(" (PH=",steps[step_i].left*LEFT_MOTOR_SIGN>0);
    put("), RIGHT "); put(steps[step_i].right>0?"forward":"backward");
    kv(" (PH=",steps[step_i].right*RIGHT_MOTOR_SIGN>0); line(")");
}

static void summary(void) {
    put("    "); put(steps[step_i].name); ks(" done: LEFT ",enc_l); ks(" counts, RIGHT ",enc_r);
    kv(" counts | peak I L ",peak_l); kv(" R ",peak_r); volts(" mA | min VIN ",min_vin); line("");
}

static void stop(uint32_t now, unsigned why) {
    stop_drive();
    output_low(A,8,0); output_low(A,9,0);
    status.reason=why;
    status.state=STOPPED;
    just_stopped=1;
    line("");
    stamp(now);
    if (why==1) line(" SEQUENCE COMPLETE. Motors asleep.");
    else { put(" *** STOPPED: "); put(reason_text[why]); line(". Motors asleep. ***"); }
    if (status.step) { put("    at step "); num(status.step); put(" "); put(steps[step_i].name);
        ks(", LEFT ",enc_l); ks(" counts, RIGHT ",enc_r); line(" counts"); }
    line("    Press START again to rerun (after 2 s).");
}

static void report(uint32_t now) {
    stamp(now); put(" "); put(steps[step_i].name); put(" "); put(phase_name[phase]);
    kv(" duty ",duty_now/10u); putc_uart('%');
    ks(" | L enc ",enc_l); ks(" (",rate_l); kv("/s) I ",left_ma); kv("mA nF",level(B,13));
    ks(" | R enc ",enc_r); ks(" (",rate_r); kv("/s) I ",right_ma); kv("mA nF",level(D,4));
    volts(" | VIN ",vin_mv); line("");
}

static void idle_report(uint32_t now) {
    stamp(now);
    put(status.state==STOPPED?" stopped":" ready");
    ks(" | L enc ",(int32_t)TIM2(0x24)); ks(" R enc ",(int16_t)(TIM3(0x24)&0xFFFFu));
    kv(" | I L ",left_ma); kv(" R ",right_ma); put("mA");
    kv(" | nF L",level(B,13)); kv(" R",level(D,4));
    volts(" | VIN ",vin_mv);
    kv(" | buttons L",level(C,2)); kv(" R",level(C,3)); kv(" S",level(D,9));
    line(status.state==IDLE?"  (press START)":"");
}

static void banner(void) {
    line("");
    line("=== MOPBOT MOTOR SEQUENCE v2, 115200 8N1, TX only ===");
    line("Press START (J17): FORWARD, BACKWARD, RIGHT, LEFT. START or a bumper stops at once.");
    kv("Each step: ramp ",RAMP_UP_MS); kv(" ms, hold ",HOLD_MS); kv(" ms at ",DUTY_PCT);
    kv("% duty, ramp down ",RAMP_DOWN_MS); kv(" ms, brake ",PAUSE_MS); line(" ms.");
    volts("Auto stop: VIN < ",VIN_MIN_MV); kv(", IPROPI > ",CURRENT_MAX_MA);
    kv(" mA, < ",STALL_COUNTS); kv(" counts per ",STALL_MS); line(" ms while holding, nFAULT low.");
    line("WHEELS OFF THE GROUND for the first runs. Pump unplugged. Left motor reversed: forward = PH low (bench 1 Dec).");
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
    uint32_t in=now-phase_at;
    read_encoders();
    if (vin_mv<min_vin) min_vin=vin_mv;
    if (left_ma>peak_l) peak_l=left_ma;
    if (right_ma>peak_r) peak_r=right_ma;
    if (now-wake_at>=5u && (!level(B,13) || !level(D,4))) { stop(now,4); return; }
    low_vin=vin_mv<VIN_MIN_MV ? low_vin+1 : 0;
    if (low_vin>=3) { stop(now,5); return; }
    high_l=left_ma>CURRENT_MAX_MA ? high_l+1 : 0;
    high_r=right_ma>CURRENT_MAX_MA ? high_r+1 : 0;
    if (high_l>=5 || high_r>=5) { stop(now,6); return; }
    if (!adc_ok) { stop(now,8); return; }
    switch (phase) {
    case PH_SET:
        if (in>=20u) { phase=PH_UP; phase_at=now; }
        break;
    case PH_UP:
        set_duty(DUTY_PCT*10u*(in>RAMP_UP_MS?RAMP_UP_MS:in)/RAMP_UP_MS);
        if (in>=RAMP_UP_MS) { phase=PH_HOLD; phase_at=now; stall_t=now; stall_l=enc_l; stall_r=enc_r; }
        break;
    case PH_HOLD:
        set_duty(DUTY_PCT*10u);
        if (now-stall_t>=STALL_MS) {
            int32_t dl=enc_l-stall_l, dr=enc_r-stall_r;
            if (dl<0) dl=-dl;
            if (dr<0) dr=-dr;
            if (dl<STALL_COUNTS || dr<STALL_COUNTS) { stop(now,7); return; }
            stall_t=now; stall_l=enc_l; stall_r=enc_r;
        }
        if (in>=HOLD_MS) { phase=PH_DOWN; phase_at=now; }
        break;
    case PH_DOWN:
        set_duty(DUTY_PCT*10u*(RAMP_DOWN_MS-(in>RAMP_DOWN_MS?RAMP_DOWN_MS:in))/RAMP_DOWN_MS);
        if (in>=RAMP_DOWN_MS) { set_duty(0); phase=PH_PAUSE; phase_at=now; }
        break;
    case PH_PAUSE:
        if (in>=PAUSE_MS) {
            summary();
            if (step_i==3) { stop(now,1); return; }
            ++step_i; begin_step(now);
        }
        break;
    }
}

static void start_run(uint32_t now) {
    line("");
    stamp(now); kv(" START pressed: run #",++status.runs); line("");
    step_i=0; status.step=0; low_vin=high_l=high_r=0;
    /* EN pins to TIM1 with zero duty, PH for step 1, then wake. */
    TIM1(0x34)=0; TIM1(0x38)=0;
    alternate(A,8,2); alternate(A,9,2);
    begin_step(now);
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
    status.magic=0x4D4F534Du;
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
    volts("VIN ",vin_mv); kv("  nFAULT L",level(B,13)); kv(" R",level(D,4));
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
            if (now-last_print>=100u) {
                rate_l=(enc_l-prev_l)*10; rate_r=(enc_r-prev_r)*10; prev_l=enc_l; prev_r=enc_r;
                last_print=now; report(now);
            }
        } else if (now-last_print>=2000u) { last_print=now; idle_report(now); }
    }
}
