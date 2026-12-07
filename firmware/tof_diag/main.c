/* Mopbot three-VL53L0X diagnostic. STM32G071RBT6, J4 transmit only, 115200 8N1.
   No motion: driver sleep, PWM, DIR, cliff emitters and IMU power are held low. */
#include <stdint.h>

#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define A 0x50000000u
#define B 0x50000400u
#define C 0x50000800u
#define D 0x50000C00u
#define IDR(p) REG((p)+0x10)
#define BS(p) REG((p)+0x18)
#define I2C(o) REG(0x40005800u+(o))
#define UART(o) REG(0x40004400u+(o))
#define SCL 10u
#define SDA 11u

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern uint8_t tof_step, tof_reg, tof_io_failed;
int tof_bring_up(unsigned address);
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
    uint32_t magic, ms, tx_bytes, tx_timeouts, fault;
} status;

/* Normally SysTick interrupts. If they never arrive, count its COUNTFLAG instead. */
static unsigned polled;
static void poll_tick(void) { if (polled && (REG(0xE000E010u)&(1u<<16))) ++status.ms; }
static uint32_t ms(void) { poll_tick(); return status.ms; }
uint32_t platform_now(void) { return ms(); }
void platform_background(void) {}
void SysTick_Handler(void) { ++status.ms; }

static void delay_ms(uint32_t n) {
    uint32_t start=ms();
    while (ms()-start<=n) __asm volatile("nop"); /* never shorter than n */
}
static void short_delay(void) { /* several microseconds at 16 MHz */
    for (unsigned i=0; i<30; ++i) __asm volatile("nop");
}

/* ---------- UART ---------- */
static void putc_uart(char c) {
    /* Loop-bounded, so it also works inside a fault with SysTick blocked. */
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
static void hex2(unsigned v) {
    const char *h="0123456789ABCDEF";
    put("0x"); putc_uart(h[(v>>4)&15]); putc_uart(h[v&15]);
}
static void hex8(const char *key, uint32_t v) {
    put(key);
    for (int i=28; i>=0; i-=4) putc_uart("0123456789ABCDEF"[(v>>i)&15u]);
}
static void kv(const char *key, uint32_t v) { put(key); num(v); }

/* ---------- GPIO ---------- */
static void pin_mode(unsigned port, unsigned pin, unsigned mode, unsigned od) {
    REG(port+4)=(REG(port+4)&~(1u<<pin))|(od<<pin);
    REG(port)=(REG(port)&~(3u<<(2*pin)))|(mode<<(2*pin));
}
static void pull(unsigned port, unsigned pin, unsigned p) { /* 0 none, 1 up, 2 down */
    REG(port+0x0C)=(REG(port+0x0C)&~(3u<<(2*pin)))|(p<<(2*pin));
}
static void output_low(unsigned port, unsigned pin, unsigned od) {
    BS(port)=1u<<(pin+16);
    pull(port,pin,0);
    pin_mode(port,pin,1,od);
}
static void alternate(unsigned port, unsigned pin, unsigned af, unsigned od) {
    unsigned shift=4*(pin%8), afr=port+0x20+4*(pin/8);
    REG(afr)=(REG(afr)&~(15u<<shift))|(af<<shift);
    pull(port,pin,0);
    pin_mode(port,pin,2,od);
}
static unsigned level(unsigned port, unsigned pin) { return (IDR(port)>>pin)&1u; }

static void outputs_off(void) {
    output_low(C,8,0);                                  /* shared driver nSLEEP */
    for (unsigned p=8; p<=10; ++p) output_low(A,p,0);   /* PWM */
    output_low(D,0,0); output_low(D,1,0);               /* DIR */
    output_low(C,0,0); output_low(C,1,0);               /* cliff emitters */
    output_low(C,12,0);                                 /* IMU power */
    for (unsigned p=9; p<=11; ++p) output_low(C,p,1);   /* XSHUT, open drain */
}

static void i2c_on(void) {
    I2C(0)=0;
    I2C(0x10)=0x00303D5Bu; /* about 100 kHz from 16 MHz, as in the app */
    alternate(B,SCL,6,1);
    alternate(B,SDA,6,1);
    I2C(0)=1;
}

static void hardware_init(void) {
    REG(0x40021034u)|=15u; /* GPIO A-D */
    (void)REG(0x40021034u);
    outputs_off();
    REG(0x40021040u)|=1u;                 /* SYSCFG */
    REG(0x40010000u)|=(1u<<9)|(1u<<10);   /* UCPD dead-battery pulls off */
    REG(0x4002103Cu)|=(1u<<17)|(1u<<22);  /* USART2, I2C2 */
    (void)REG(0x4002103Cu);
    UART(0)=0;
    UART(0x0C)=139;                       /* 16 MHz / 115200 */
    alternate(D,5,0,0);
    UART(0)=1u|(1u<<3);                   /* UE, TE */
    pull(B,0,2); pin_mode(B,0,0,0);       /* INT inputs, pulled down */
    pull(B,1,2); pin_mode(B,1,0,0);
    pull(B,5,2); pin_mode(B,5,0,0);
    i2c_on();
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

/* ---------- Hardware I2C2 ---------- */
static int wait_i2c(uint32_t mask) {
    uint32_t start=ms();
    do {
        uint32_t f=I2C(0x18);
        if (f&0x710u) return 0;
        if (f&mask) return 1;
    } while (ms()-start<6);
    return 0;
}
static int bus_failed(void) {
    I2C(0)=0; (void)I2C(0); (void)I2C(0); I2C(0)=1;
    I2C(0x1C)=0x3F38u;
    return 0;
}
int bus_write(unsigned addr, uint8_t reg, const uint8_t *data, unsigned n) {
    if (addr>127 || n>63) return 0;
    I2C(0x1C)=0x3F38u;
    I2C(4)=(addr<<1)|((n+1)<<16)|(1u<<25)|(1u<<13);
    if (!wait_i2c(2)) return bus_failed();
    I2C(0x28)=reg;
    for (unsigned i=0; i<n; ++i) {
        if (!wait_i2c(2)) return bus_failed();
        I2C(0x28)=data[i];
    }
    if (!wait_i2c(0x20)) return bus_failed();
    I2C(0x1C)=0x20;
    return 1;
}
int bus_read(unsigned addr, uint8_t reg, uint8_t *data, unsigned n) {
    if (addr>127 || !n || n>64) return 0;
    I2C(0x1C)=0x3F38u;
    I2C(4)=(addr<<1)|(1u<<16)|(1u<<13);
    if (!wait_i2c(2)) return bus_failed();
    I2C(0x28)=reg;
    if (!wait_i2c(0x40)) return bus_failed();
    I2C(4)=(addr<<1)|(1u<<10)|(n<<16)|(1u<<25)|(1u<<13);
    for (unsigned i=0; i<n; ++i) {
        if (!wait_i2c(4)) return bus_failed();
        data[i]=(uint8_t)I2C(0x24);
    }
    if (!wait_i2c(0x20)) return bus_failed();
    I2C(0x1C)=0x20;
    return 1;
}
static int present(unsigned addr) { uint8_t v; return bus_read(addr,0xC0,&v,1); }

/* ---------- Bit-banged I2C: bus recovery and swapped-wire probe ---------- */
static void bb_begin(void) {
    I2C(0)=0;
    BS(B)=(1u<<SCL)|(1u<<SDA); /* released */
    pin_mode(B,SCL,1,1);
    pin_mode(B,SDA,1,1);
    short_delay();
}
static void bb_set(unsigned pin, unsigned v) {
    BS(B)=1u<<(v?pin:pin+16);
    short_delay();
}
static void bb_start(unsigned c, unsigned d) { bb_set(d,1); bb_set(c,1); bb_set(d,0); bb_set(c,0); }
static void bb_stop(unsigned c, unsigned d) { bb_set(c,0); bb_set(d,0); bb_set(c,1); bb_set(d,1); }
static unsigned bb_bit(unsigned c, unsigned d, unsigned v) {
    bb_set(d,v); bb_set(c,1);
    unsigned r=level(B,d);
    bb_set(c,0);
    return r;
}
static int bb_tx(unsigned c, unsigned d, unsigned v) {
    for (int i=7; i>=0; --i) bb_bit(c,d,(v>>i)&1u);
    return !bb_bit(c,d,1); /* ACK is low */
}
static void recover_bus(void) {
    bb_begin();
    for (unsigned i=0; i<9 && !level(B,SDA); ++i) { bb_set(SCL,0); bb_set(SCL,1); }
    bb_stop(SCL,SDA);
    i2c_on();
}
/* True only if a VL53L0X answers with its ID while SDA and SCL are exchanged. */
static int swapped_sensor(void) {
    unsigned c=SDA, d=SCL, v=0;
    bb_begin();
    int ok=level(B,SCL) && level(B,SDA);
    if (ok) {
        bb_start(c,d);
        ok=bb_tx(c,d,0x52) && bb_tx(c,d,0xC0);
        if (ok) {
            bb_stop(c,d);
            bb_start(c,d);
            ok=bb_tx(c,d,0x53);
            if (ok) {
                for (unsigned i=0; i<8; ++i) v=(v<<1)|bb_bit(c,d,1);
                bb_bit(c,d,1); /* NACK */
            }
        }
        bb_stop(c,d);
    }
    recover_bus();
    return ok && v==0xEE;
}

/* ---------- Sensors ---------- */
enum code { WAITING, RUNNING, SCL_LOW, SDA_LOW, AWAKE, XSHUT_HIGH, XSHUT_LOW,
            NO_ACK, SWAPPED, BAD_ID, INIT, LOST };
static const char *const code_name[]={"WAITING","RUNNING","SCL_STUCK_LOW","SDA_STUCK_LOW",
    "ALREADY_AWAKE","XSHUT_STUCK_HIGH","XSHUT_STUCK_LOW","NO_ACK","SDA_SCL_SWAPPED","BAD_ID",
    "INIT_FAILED","LOST"};
static const char *const hint[]={"","",
    "SCL is low with the bus idle. Check for a short, missing pull-up, or unpowered module.",
    "SDA is low with the bus idle. Check for a short, missing pull-up, or unpowered module.",
    "A sensor answers at 0x29 that should be shut down. Its XSHUT wire is open or on the wrong pin.",
    "The MCU drives XSHUT low but reads high. Check for a short to a supply.",
    "Nothing answers and XSHUT stays low. Normal if unplugged; else check XSHUT, VIN and GND.",
    "Nothing answers at 0x29. Check VIN, GND, SDA, SCL at this module.",
    "A VL53L0X answers with SDA and SCL exchanged. Check that pair in the connected cable.",
    "Something answered but the ID bytes are not a VL53L0X (expect EE AA).",
    "The sensor answered, then setup failed. Suspect a loose wire, supply dip, or bad module.",
    "It was ranging and stopped. Suspect a loose wire or supply dip. Retrying."};

static const char *const name[]={"LEFT","CENTER","RIGHT"};
static const char *const port[]={"J8","J9","J12"};
static const uint8_t int_pin[]={0,1,5};

static struct sensor {
    uint8_t code, has_sample, dev_status, errors_in_row;
    uint16_t mm, signal, ambient;          /* rates are Q9.7 MCPS */
    uint32_t tick, samples, errors, sum, count, lo, hi, drops;
} s[3];

static void xshut(unsigned i, unsigned released) { BS(C)=1u<<(9+i+(released?0:16)); }

static unsigned idle_fault(void) {
    if (!level(B,SCL)) return SCL_LOW;
    if (!level(B,SDA)) return SDA_LOW;
    return 0;
}

static void explain(unsigned i) {
    put("  "); put(name[i]); put(" ("); put(port[i]); put("): ");
    put(code_name[s[i].code]);
    if (hint[s[i].code][0]) { put(" - "); put(hint[s[i].code]); }
    put("\r\n");
}

static void attempt(unsigned i, int verbose) {
    struct sensor *r=&s[i];
    unsigned code, down, up=0, others=0;
    uint8_t id[3]={0,0,0};
    xshut(i,0);
    delay_ms(5);
    down=level(C,9+i);
    if (idle_fault()) { recover_bus(); short_delay(); }
    code=idle_fault();
    if (!code && down) code=XSHUT_HIGH;
    if (!code && present(0x29)) code=AWAKE;
    if (!code) {
        xshut(i,1);
        delay_ms(20);
        up=level(C,9+i);
        for (unsigned j=0; j<3; ++j) if (j!=i && s[j].code==RUNNING) others=1;
        if (present(0x29)) {
            if (!bus_read(0x29,0xC0,id,3) || id[0]!=0xEE || id[1]!=0xAA) code=BAD_ID;
            else code=tof_bring_up(0x2Au+i)?RUNNING:INIT;
        } else {
            code=up?NO_ACK:XSHUT_LOW;
            /* The probe would disturb sensors that are already ranging. */
            if (others) { if (r->code==SWAPPED) code=SWAPPED; }
            else if (swapped_sensor()) code=SWAPPED;
        }
    }
    unsigned changed=code!=r->code;
    if (verbose || changed) {
        put("  "); put(name[i]); put(" ("); put(port[i]); put(")");
        kv(" xshut_low=",down); kv(" xshut_released=",up);
        kv(" int_pin=",level(B,int_pin[i]));
        if (code==BAD_ID || code==RUNNING || code==INIT) {
            put(" id="); hex2(id[0]); putc_uart(' '); hex2(id[1]); putc_uart(' '); hex2(id[2]);
        }
        if (code==INIT) {
            kv(" step=",tof_step); put(" reg="); hex2(tof_reg);
            put(tof_io_failed?" i2c_error":" timeout_or_mismatch");
        }
        put("\r\n");
    }
    r->code=(uint8_t)code;
    if (code==RUNNING) {
        r->has_sample=0; r->errors_in_row=0; r->count=0;
        r->tick=status.ms;
    } else {
        xshut(i,0);
    }
    if (verbose || changed) explain(i);
}

static void sample(unsigned i) {
    struct sensor *r=&s[i];
    uint8_t ready, d[12], clear=1;
    unsigned addr=0x2Au+i;
    if (r->code!=RUNNING) return;
    int ok=bus_read(addr,0x13,&ready,1);
    if (ok && (ready&7u)) {
        ok=bus_read(addr,0x14,d,12) && bus_write(addr,0x0B,&clear,1);
        if (ok) {
            r->dev_status=(d[0]>>3)&15u;
            r->signal=(uint16_t)((d[6]<<8)|d[7]);
            r->ambient=(uint16_t)((d[8]<<8)|d[9]);
            r->mm=(uint16_t)((d[10]<<8)|d[11]);
            r->tick=status.ms;
            r->has_sample=1;
            ++r->samples;
            if (r->dev_status==11 && r->mm && r->mm<2000) {
                if (!r->count) { r->sum=0; r->lo=r->hi=r->mm; }
                if (r->mm<r->lo) r->lo=r->mm;
                if (r->mm>r->hi) r->hi=r->mm;
                r->sum+=r->mm;
                ++r->count;
            }
        }
    }
    if (ok) r->errors_in_row=0;
    else { ++r->errors; ++r->errors_in_row; }
    if (r->errors_in_row>=10 || status.ms-r->tick>=1500) {
        ++r->drops;
        xshut(i,0);
        r->code=LOST;
        explain(i);
    }
}

static const char *range_text(unsigned st) { /* grouping follows the ST API */
    if (st>=1 && st<=3) return "HARDWARE_FAIL";
    if (st==4) return "NO_TARGET_OR_WEAK";
    if (st==5) return "NOISY";
    if (st==6 || st==9) return "OUT_OF_RANGE";
    if (st==8 || st==10) return "TOO_CLOSE";
    return "NO_VALID_RESULT";
}
static void rate(const char *key, uint32_t q) { /* MCPS, two decimals */
    uint32_t h=q*100u/128u;
    put(key); num(h/100u); putc_uart('.');
    putc_uart((char)('0'+h/10u%10u)); putc_uart((char)('0'+h%10u));
}

static void report(void) {
    uint32_t now=status.ms;
    kv("t=",now/1000u); putc_uart('.'); putc_uart((char)('0'+now/100u%10u)); putc_uart('s');
    for (unsigned i=0; i<3; ++i) {
        struct sensor *r=&s[i];
        put(" | "); put(name[i]); putc_uart(' ');
        if (r->code!=RUNNING) { put(code_name[r->code]); continue; }
        if (!r->has_sample) { put("NO_DATA_YET"); continue; }
        if (now-r->tick>=500) put("STALE");
        else if (r->dev_status==11 && r->mm && r->mm<2000) {
            num(r->mm); put("mm");
            if (r->count) { kv(" avg ",r->sum/r->count); kv(" [",r->lo); kv("-",r->hi); putc_uart(']'); }
        } else {
            put(range_text(r->dev_status)); kv("(raw ",r->mm); kv(",st ",r->dev_status); putc_uart(')');
        }
        rate(" sig ",r->signal); rate(" amb ",r->ambient);
        kv(" n ",r->samples); kv(" err ",r->errors); kv(" drop ",r->drops);
        r->count=0;
    }
    put("\r\n");
}

static void banner(void) {
    line("");
    line("=== MOPBOT TOF DIAG v2, 115200 8N1, TX only, motors/pump off ===");
    line("J8=LEFT J9=CENTER J12=RIGHT. Pins: 1=3.3V 2=GND 3=SDA 4=SCL 5=XSHUT 6=INT");
}

/* Repeated so a terminal opened late still gets the explanation. */
static void summary(void) {
    banner();
    for (unsigned i=0; i<3; ++i) explain(i);
}

/* v1 froze at its first timer wait after power-on. Print the boot state while
   interrupts are still masked, then set the vector table and prove ticks arrive. */
static unsigned ticking(void) {
    uint32_t start=status.ms;
    for (uint32_t i=0; i<200000u; ++i) if (status.ms-start>=3) return 1;
    return 0;
}
static void timer_start(void) {
    hex8("Boot: vtor=",REG(0xE000ED08u));
    hex8(" syscfg=",REG(0x40010000u));
    volatile const uint32_t *zero;
    __asm volatile("movs %0, #0" : "=l"(zero) : : "cc"); /* boot alias, not a null bug */
    hex8(" at0=",zero[0]); hex8(" at4=",zero[1]); hex8(" at3C=",zero[15]);
    hex8(" acr=",REG(0x40022000u)); hex8(" optr=",REG(0x40022020u));
    line(zero[15]==(uintptr_t)SysTick_Handler?"  vectors OK":"  VECTORS NOT OURS");
    hex8("Timer: csr=",REG(0xE000E010u)); hex8(" cvr=",REG(0xE000E018u));
    hex8(" icsr=",REG(0xE000ED04u)); line("");
    line("Starting timer...");
    /* Let the last character leave, so a freeze below is unambiguous. */
    for (uint32_t i=0; i<20000u && !(UART(0x1C)&(1u<<6)); ++i) __asm volatile("nop");
    REG(0xE000ED08u)=0x08000000u;
    __asm volatile("dsb"); __asm volatile("isb"); __asm volatile("cpsie i");
    if (ticking()) { line("Timer OK (interrupt)"); return; }
    uint32_t primask;
    __asm volatile("mrs %0, primask" : "=r"(primask));
    hex8("TIMER INTERRUPT NOT ARRIVING: csr=",REG(0xE000E010u));
    hex8(" cvr=",REG(0xE000E018u)); hex8(" icsr=",REG(0xE000ED04u));
    kv(" primask=",primask); line("");
    __asm volatile("cpsid i");
    REG(0xE000E010u)=5; /* no interrupt, keep counting */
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
    status.magic=0x4D4F5444u;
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
    delay_ms(20);
    if (idle_fault()) recover_bus();
    kv("Idle bus: SCL=",level(B,SCL)); kv(" SDA=",level(B,SDA)); line("  (1 1 expected)");
    if (!idle_fault()) {
        put("Scan with all XSHUT low:");
        unsigned found=0;
        for (unsigned a=8; a<0x78; ++a) if (present(a)) { putc_uart(' '); hex2(a); ++found; }
        line(found?"  <- nothing should answer; check XSHUT wiring":" none (expected)");
    }
    line("Starting sensors:");
    for (unsigned i=0; i<3; ++i) attempt(i,1);
    uint32_t last_report=status.ms, last_try=status.ms, last_summary=status.ms;
    unsigned next=0;
    for (;;) {
        for (unsigned i=0; i<3; ++i) sample(i);
        uint32_t now=status.ms;
        if (now-last_report>=500) { last_report=now; report(); }
        if (now-last_summary>=15000) { last_summary=now; summary(); }
        if (now-last_try>=2000) { /* retry one failed sensor at a time */
            for (unsigned k=0; k<3; ++k) {
                unsigned i=next;
                next=next==2?0:next+1;
                if (s[i].code!=RUNNING) { attempt(i,0); break; }
            }
            last_try=status.ms;
        }
        delay_ms(10);
    }
}
