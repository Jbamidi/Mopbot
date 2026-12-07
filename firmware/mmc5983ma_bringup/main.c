/* Custom Mopbot STM32G071RBT6 only. No actuation. MMC5983MA identity and single-shot magnetic sampling.
 * Deliberate shared sensor power, then MEMSIC register access over GPIO I2C.
 * HSI16 reset clock. No HAL, interrupts, option-byte or Flash modifications.
 */
#include <stdint.h>
#define REG(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define A 0x50000000u
#define B 0x50000400u
#define C 0x50000800u
#define D 0x50000C00u
#define MODE(p) REG((p)+0x00u)
#define TYPE(p) REG((p)+0x04u)
#define PULL(p) REG((p)+0x0Cu)
#define IDR(p) REG((p)+0x10u)
#define ODR(p) REG((p)+0x14u)
#define BSRR(p) REG((p)+0x18u)
#define RCC_IOPENR REG(0x40021034u)
#define RCC_APBENR2 REG(0x40021040u)
#define SYST_CSR REG(0xE000E010u)
#define SYST_RVR REG(0xE000E014u)
#define SYST_CVR REG(0xE000E018u)
#define BUS ((1u<<8)|(1u<<9))
struct status_block {
    uint32_t magic, tick_ms, fault, outputs_ok;
    uint32_t chip_id, good_reads, bus_levels, stage;
    uint32_t command, state, sensor_on, address;
    uint32_t attempts, last_id, otp_status, reserved_error;
    int32_t mx, my, mz;
    uint32_t raw_x, raw_y, raw_z;
    uint32_t samples, sample_tick, sensor_status, set_count;
    uint32_t sequence, stale_polls, bus_register, initialized, reserved0, reserved1;
};
__attribute__((section(".bringup"),used)) volatile struct status_block status;
_Static_assert(sizeof(struct status_block)==128, "status layout");
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
__attribute__((section(".isr_vector"),used)) const uintptr_t vectors[48]={
    [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,
    [2 ... 47]=(uintptr_t)Default_Handler
};
static void output(uint32_t p,unsigned n,unsigned od,unsigned high) {
    BSRR(p)=1u<<(n+(high?0u:16u));
    TYPE(p)=(TYPE(p)&~(1u<<n))|(od<<n);
    PULL(p)&=~(3u<<(2u*n));
    MODE(p)=(MODE(p)&~(3u<<(2u*n)))|(1u<<(2u*n));
}
static void bus_float(void) {
    /* Release bus BEFORE removing sensor supply. No internal pullups. */
    MODE(B)&=~((3u<<16)|(3u<<18));
    PULL(B)&=~((3u<<16)|(3u<<18));
}
static void sensor_off(void) {
    bus_float();
    BSRR(C)=1u<<28;
    status.sensor_on=0;
}
void Default_Handler(void) {
    BSRR(C)=0x1F03u<<16;
    BSRR(A)=0x700u<<16;
    BSRR(D)=3u<<16;
    sensor_off(); status.fault=1; status.state=5;
    for(;;) __asm volatile("nop");
}
static void poll_tick(void) { if(SYST_CSR&(1u<<16)) ++status.tick_ms; }
static void wait_ms(uint32_t duration) {
    uint32_t start=status.tick_ms;
    while((uint32_t)(status.tick_ms-start)<duration) poll_tick();
}
/* Deliberately slow GPIO bus; actual frequency must be measured, not calibrated.
 * At HSI16 each volatile loop iteration exceeds one cycle; 160 iterations means
 * each half period exceeds 10us, hence below 50kHz excluding stretch/overhead. */
static void half_period(void) {
    for(volatile unsigned i=0;i<160u;++i) __asm volatile("nop");
    poll_tick();
}
static void sda(unsigned high) { BSRR(B)=1u<<(high?9u:25u); }
static void scl_low(void) { BSRR(B)=1u<<24; half_period(); }
static unsigned scl_high(void) {
    BSRR(B)=1u<<8;
    for(unsigned i=0;i<10000u;++i) {
        if(IDR(B)&(1u<<8)) { half_period(); return 1; }
    }
    status.fault=4; return 0;
}
/* Not inlined to permit focused compiled-code SDA sampling tests. */
__attribute__((noinline)) unsigned sample_sda(void) { return (IDR(B)>>9)&1u; }
static unsigned start(void) {
    sda(1); half_period();
    if(!scl_high()) return 0;
    sda(0); half_period(); scl_low(); return 1;
}
static unsigned stop(void) {
    sda(0); half_period();
    if(!scl_high()) return 0;
    sda(1); half_period(); return 1;
}
static unsigned write_byte(uint8_t value) {
    for(unsigned i=0;i<8;++i) {
        sda((value&0x80u)!=0); half_period();
        if(!scl_high()) return 0;
        scl_low(); value<<=1;
    }
    sda(1); half_period();
    if(!scl_high()) return 0;
    unsigned ack=!sample_sda(); scl_low(); return ack;
}
static unsigned read_byte(uint8_t *value, unsigned ack) {
    uint8_t data=0; sda(1); half_period();
    for(unsigned i=0;i<8;++i) {
        if(!scl_high()) return 0;
        data=(uint8_t)((data<<1)|sample_sda()); scl_low();
    }
    /* ACK intermediate bytes, NACK the last byte. */
    sda(!ack); half_period(); if(!scl_high()) return 0;
    scl_low(); *value=data; return 1;
}
/* Retain function boundaries for compiled control-flow fault injection tests. */
__attribute__((noinline,noclone)) unsigned write_regs(uint8_t reg,const uint8_t *data,unsigned len) {
    status.bus_register=reg;
    if((IDR(B)&BUS)!=BUS) { status.fault=3; return 0; }
    if(!start()) return 0;
    if(!write_byte(0x60u)) { if(!status.fault) status.fault=5; return 0; }
    if(!write_byte(reg)) { if(!status.fault) status.fault=6; return 0; }
    for(unsigned n=0;n<len;++n)
        if(!write_byte(data[n])) { if(!status.fault) status.fault=9; return 0; }
    if(!stop()) return 0;
    wait_ms(2); return 1;
}
__attribute__((noinline,noclone)) unsigned read_regs(uint8_t reg,uint8_t *data,unsigned len) {
    status.bus_register=reg;
    if((IDR(B)&BUS)!=BUS) { status.fault=3; return 0; }
    if(!start()) return 0;
    if(!write_byte(0x60u)) { if(!status.fault) status.fault=5; return 0; }
    if(!write_byte(reg)) { if(!status.fault) status.fault=6; return 0; }
    /* MEMSIC register read: repeated START after register-pointer byte. */
    if(!start()) return 0;
    if(!write_byte(0x61u)) { if(!status.fault) status.fault=7; return 0; }
    for(unsigned n=0;n<len;++n) if(!read_byte(&data[n],n+1u<len)) return 0;
    return stop();
}
static unsigned wr(uint8_t reg,uint8_t value) { return write_regs(reg,&value,1); }
static unsigned initialize_sensor(void) {
    uint8_t value=0;
    status.stage=1;
    for(unsigned n=0;n<8;++n) {
        ++status.attempts;
        if(!read_regs(0x2Fu,&value,1)) return 0;
        status.chip_id=value; status.last_id=value;
        if(value!=0x30u) { status.fault=8; return 0; }
        ++status.good_reads; wait_ms(2);
    }
    status.stage=2;
    if(!read_regs(8,&value,1)) return 0;
    status.otp_status=value;
    if(!(value&0x10u)) { status.fault=10; return 0; }
    /* BW00 (8ms measurement), all axes enabled, continuous mode off. */
    if(!wr(0x0Au,0)||!wr(0x0Bu,0)||!wr(9,0x08u)) return 0;
    wait_ms(10); status.set_count=1;
    if(!wr(9,0x20u)) return 0; /* automatic set/reset, INT disabled */
    status.initialized=1; status.stage=3; return 1;
}
static unsigned sample_magnetic(void) {
    uint8_t flags=0,data[7];
    status.stage=4;
    if(!wr(9,0x21u)) return 0; /* Auto_SR + magnetic measurement */
    unsigned done=0;
    for(unsigned n=0;n<30;++n) {
        wait_ms(2);
        if(!read_regs(8,&flags,1)) return 0;
        status.sensor_status=flags; ++status.stale_polls;
        if(flags&1u) { done=1; break; }
    }
    if(!done) { status.fault=13; return 0; }
    status.stage=5;
    if(!read_regs(0,data,7)) return 0;
    /* Next TM_M clears measurement-done; INT is disabled, so no W1C needed. */
    /* Register order is MSB first, with final two bits in shared XYZout2. */
    uint32_t x=((uint32_t)data[0]<<10)|((uint32_t)data[1]<<2)|((data[6]>>6)&3u);
    uint32_t y=((uint32_t)data[2]<<10)|((uint32_t)data[3]<<2)|((data[6]>>4)&3u);
    uint32_t z=((uint32_t)data[4]<<10)|((uint32_t)data[5]<<2)|((data[6]>>2)&3u);
    ++status.sequence;
    status.raw_x=x; status.raw_y=y; status.raw_z=z;
    status.mx=(int32_t)x-131072; status.my=(int32_t)y-131072; status.mz=(int32_t)z-131072;
    status.sample_tick=status.tick_ms; ++status.samples; ++status.sequence;
    status.stage=6; return 1;
}
static unsigned safe_outputs(void) {
    unsigned bad=(ODR(A)&0x700u)|(ODR(D)&3u)|(ODR(C)&0xF03u);
    bad|=((ODR(C)>>12)&1u)^status.sensor_on;
    for(unsigned pin=8;pin<=10;++pin) bad|=((MODE(A)>>(2*pin))&3u)^1u;
    bad|=((MODE(C)>>16)&3u)^1u;
    bad|=((MODE(C)>>24)&3u)^1u;
    for(unsigned pin=0;pin<2;++pin) bad|=((MODE(D)>>(2*pin))&3u)^1u;
    return !bad;
}
void Reset_Handler(void) {
    __asm volatile("cpsid i");
    uint32_t *src=&_sidata;
    for(uint32_t *dst=&_sdata;dst<&_edata;) *dst++=*src++;
    for(uint32_t *dst=&_sbss;dst<&_ebss;) *dst++=0;
    volatile uint32_t *words=(volatile uint32_t *)&status;
    for(unsigned i=0;i<32;++i) words[i]=0;
    RCC_IOPENR|=15u; (void)RCC_IOPENR;
    output(C,8,0,0);
    output(A,8,0,0); output(A,9,0,0); output(A,10,0,0);
    output(D,0,0,0); output(D,1,0,0);
    output(C,12,0,0); output(C,0,0,0); output(C,1,0,0);
    output(C,9,1,0); output(C,10,1,0); output(C,11,1,0);
    bus_float();
    MODE(C)&=~((3u<<12)|(3u<<14));
    PULL(C)&=~((3u<<12)|(3u<<14)); /* Interrupt inputs, no backpower */
    RCC_APBENR2|=1u; (void)RCC_APBENR2;
    REG(0x40010000u)|=(1u<<9)|(1u<<10); /* disable UCPD dead-battery pulls */
    SYST_CSR=0; SYST_RVR=15999; SYST_CVR=0; SYST_CSR=5;
    status.state=1; status.address=0x30; status.magic=0x4D4F5047u;
    uint32_t last_poll=0;
    for(;;) {
        poll_tick();
        status.outputs_ok=safe_outputs();
        if(!status.outputs_ok) {
            BSRR(C)=0x1F03u<<16; BSRR(A)=0x700u<<16; BSRR(D)=3u<<16;
            sensor_off(); status.fault=2; status.state=5;
        }
        status.bus_levels=(IDR(B)>>8)&3u; /* bit0 SCL, bit1 SDA */
        if(status.command==3u) { sensor_off(); status.state=4; }
        if(status.state==1u && status.command==1u && !status.fault) {
            /* No bus drive while off. Allow a full off interval before power. */
            wait_ms(50);
            BSRR(C)=1u<<12; status.sensor_on=1; wait_ms(20);
            status.state=2; /* Rail measurement stage, bus remains floating. */
        }
        if(status.state==2u && status.command==2u && !status.fault) {
            output(B,8,1,1); output(B,9,1,1);
            status.state=6; /* initializing; no automatic retry */
            if(!initialize_sensor()) { sensor_off(); status.state=5; }
            else { status.state=3; last_poll=status.tick_ms; }

        }
        if(status.state==3u && (uint32_t)(status.tick_ms-last_poll)>=100u) {
            last_poll=status.tick_ms;
            if(!sample_magnetic()) { sensor_off(); status.state=5; }
        }
    }
}
