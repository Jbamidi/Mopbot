/* Custom Mopbot STM32G071RBT6, one VL53L0X at a time. No actuator path.
 * HSI16 reset clock; GPIO open-drain PB10 SCL / PB11 SDA. */
#include <stdint.h>
#include "config.h"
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
#define BUS ((1u<<10)|(1u<<11))
struct status_block {
 uint32_t magic,tick_ms,fault,outputs_ok;
 uint32_t model_id,good_reads,bus_levels,stage;
 uint32_t command,state,xshut_released,address;
 uint32_t attempts,last_id,revision,position;
 uint32_t distance_mm,raw_range_status,device_status,interrupt_status;
 uint32_t samples,sample_tick,sequence,ready_polls;
 uint32_t signal_rate_q9_7,ambient_rate_q9_7,spad_q8_8,gpio_level;
 uint32_t bus_register,initialized,timing_budget_us,reserved;
};
__attribute__((section(".bringup"),used)) volatile struct status_block status;
_Static_assert(sizeof(struct status_block)==128,"status layout");
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
extern unsigned tof_initialize(void);
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
__attribute__((section(".isr_vector"),used)) const uintptr_t vectors[48]={
 [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,[2 ... 47]=(uintptr_t)Default_Handler
};
static void output(uint32_t p,unsigned n,unsigned od,unsigned high) {
 BSRR(p)=1u<<(n+(high?0u:16u));
 TYPE(p)=(TYPE(p)&~(1u<<n))|(od<<n);
 PULL(p)&=~(3u<<(2u*n));
 MODE(p)=(MODE(p)&~(3u<<(2u*n)))|(1u<<(2u*n));
}
static void bus_float(void) {
 MODE(B)&=~((3u<<20)|(3u<<22)); PULL(B)&=~((3u<<20)|(3u<<22));
}
void sensor_shutdown(void) {
 BSRR(C)=0xE00u<<16; /* all three shutdowns low, never push-pull high */
 status.xshut_released=0; bus_float();
}
static void poll_tick(void) { if(SYST_CSR&(1u<<16)) ++status.tick_ms; }
uint32_t platform_millis(void) { poll_tick(); return status.tick_ms; }
static void wait_ms(uint32_t n) {
 uint32_t start=status.tick_ms;
 while((uint32_t)(status.tick_ms-start)<n) poll_tick();
}
void Default_Handler(void) {
 BSRR(C)=0x1F03u<<16; BSRR(A)=0x700u<<16; BSRR(D)=3u<<16;
 sensor_shutdown(); status.fault=1; status.state=5;
 for(;;) __asm volatile("nop");
}
static void half_period(void) {
    for(volatile unsigned i=0;i<160u;++i) __asm volatile("nop");
    poll_tick();
}
static void sda(unsigned high) { BSRR(B)=1u<<(high?11u:27u); }
static void scl_low(void) { BSRR(B)=1u<<26; half_period(); }
static unsigned scl_high(void) {
    BSRR(B)=1u<<10;
    for(unsigned i=0;i<10000u;++i) {
        if(IDR(B)&(1u<<10)) { half_period(); return 1; }
    }
    status.fault=4; return 0;
}
/* Not inlined to permit focused compiled-code SDA sampling tests. */
__attribute__((noinline)) unsigned sample_sda(void) { return (IDR(B)>>11)&1u; }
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
__attribute__((noinline,noclone)) unsigned bus_write_reg(uint8_t reg,const uint8_t *data,unsigned len) {
    if(status.fault) return 0;
    status.bus_register=reg;
    if((IDR(B)&BUS)!=BUS) { status.fault=3; return 0; }
    if(!start()) return 0;
    if(!write_byte(0x52u)) { if(!status.fault) status.fault=5; return 0; }
    if(!write_byte(reg)) { if(!status.fault) status.fault=6; return 0; }
    for(unsigned n=0;n<len;++n)
        if(!write_byte(data[n])) { if(!status.fault) status.fault=9; return 0; }
    if(!stop()) return 0;
    return 1;
}
__attribute__((noinline,noclone)) unsigned bus_read_reg(uint8_t reg,uint8_t *data,unsigned len) {
    if(status.fault) return 0;
    status.bus_register=reg;
    if((IDR(B)&BUS)!=BUS) { status.fault=3; return 0; }
    if(!start()) return 0;
    if(!write_byte(0x52u)) { if(!status.fault) status.fault=5; return 0; }
    if(!write_byte(reg)) { if(!status.fault) status.fault=6; return 0; }
    /* VL53L0X register read: repeated START after register-pointer byte. */
    if(!start()) return 0;
    if(!write_byte(0x53u)) { if(!status.fault) status.fault=7; return 0; }
    for(unsigned n=0;n<len;++n) if(!read_byte(&data[n],n+1u<len)) return 0;
    return stop();
}

/* The C++ adapter calls these on failure. Latch the first fault, physically
 * assert shutdown and refuse subsequent transactions; never silently retry. */
unsigned platform_fault(void) { return status.fault; }
void platform_bus_failed(void) { sensor_shutdown(); }
static unsigned safe_outputs(void) {
 unsigned bad=(ODR(A)&0x700u)|(ODR(D)&3u)|(ODR(C)&0x1103u);
 uint32_t expected=status.xshut_released ? (1u<<TOF_XSHUT_PIN):0u;
 bad|=(ODR(C)&0xE00u)^expected;
 for(unsigned n=8;n<=10;++n) bad|=((MODE(A)>>(2*n))&3u)^1u;
 for(unsigned n=0;n<=1;++n) bad|=((MODE(D)>>(2*n))&3u)^1u;
 for(unsigned n=8;n<=12;++n) bad|=((MODE(C)>>(2*n))&3u)^1u;
 bad|=(TYPE(C)&0xE00u)^0xE00u;
 return !bad;
}
static unsigned identify(void) {
 uint8_t id=0;
 status.stage=1;
 for(unsigned n=0;n<8;++n) {
  ++status.attempts;
  if(!bus_read_reg(0xC0,&id,1)) return 0;
  status.model_id=id; status.last_id=id;
  if(id!=0xEE) { status.fault=8; return 0; }
  ++status.good_reads;
 }
 if(!bus_read_reg(0xC2,&id,1)) return 0;
 status.revision=id; return 1;
}
/* Exposed boundary for compiled state-machine tests; physical bus tests separate. */
__attribute__((noinline,noclone)) unsigned tof_sample(void) {
 uint8_t ready=0,data[12],clear=1;
 status.stage=4;
 uint32_t start_ms=status.tick_ms;
 for(;;) {
  if(!bus_read_reg(0x13,&ready,1)) return 0;
  ++status.ready_polls;
  if(ready&7u) break;
  if((uint32_t)(status.tick_ms-start_ms)>=500u) { status.fault=13; return 0; }
  wait_ms(2);
 }
 status.stage=5;
 if(!bus_read_reg(0x14,data,12)) return 0;
 if(!bus_write_reg(0x0B,&clear,1)) return 0;
 ++status.sequence;
 status.distance_mm=((uint32_t)data[10]<<8)|data[11];
 status.raw_range_status=data[0]; status.device_status=(data[0]>>3)&15u;
 status.interrupt_status=ready;
 status.spad_q8_8=((uint32_t)data[2]<<8)|data[3];
 status.signal_rate_q9_7=((uint32_t)data[6]<<8)|data[7];
 status.ambient_rate_q9_7=((uint32_t)data[8]<<8)|data[9];
 status.sample_tick=status.tick_ms; ++status.samples; ++status.sequence;
 status.stage=6; return 1;
}
void Reset_Handler(void) {
 __asm volatile("cpsid i");
 uint32_t *src=&_sidata;
 for(uint32_t *dst=&_sdata;dst<&_edata;) *dst++=*src++;
 for(uint32_t *dst=&_sbss;dst<&_ebss;) *dst++=0;
 volatile uint32_t *words=(volatile uint32_t *)&status;
 for(unsigned i=0;i<32;++i) words[i]=0;
 RCC_IOPENR|=15u; (void)RCC_IOPENR;
 output(C,8,0,0); output(A,8,0,0); output(A,9,0,0); output(A,10,0,0);
 output(D,0,0,0); output(D,1,0,0);
 output(C,12,0,0); output(C,0,0,0); output(C,1,0,0);
 output(C,9,1,0); output(C,10,1,0); output(C,11,1,0);
 bus_float();
 /* PB0, PB1, PB5 interrupts input/no pull. Preserve PA13/PA14 SWD. */
 MODE(B)&=~((3u<<0)|(3u<<2)|(3u<<10));
 PULL(B)&=~((3u<<0)|(3u<<2)|(3u<<10));
 RCC_APBENR2|=1u; (void)RCC_APBENR2;
 REG(0x40010000u)|=(1u<<9)|(1u<<10);
 SYST_CSR=0; SYST_RVR=15999; SYST_CVR=0; SYST_CSR=5;
 status.state=1; status.address=0x29; status.position=TOF_POSITION;
 status.magic=TOF_MAGIC; uint32_t last_poll=0;
 for(;;) {
  poll_tick(); status.outputs_ok=safe_outputs();
  if(!status.outputs_ok) {
   BSRR(C)=0x1F03u<<16; BSRR(A)=0x700u<<16; BSRR(D)=3u<<16;
   sensor_shutdown(); status.fault=2; status.state=5;
  }
  status.bus_levels=(IDR(B)>>10)&3u;
  status.gpio_level=(IDR(B)>>TOF_INT_PIN)&1u;
  if(status.command==3u && !status.fault) { sensor_shutdown(); status.state=4; }
  if(status.state==1u && status.command==1u && !status.fault) {
   wait_ms(50); BSRR(C)=1u<<TOF_XSHUT_PIN;
   status.xshut_released=1; wait_ms(20); status.state=2;
  }
  if(status.state==2u && status.command==2u && !status.fault) {
   output(B,10,1,1); output(B,11,1,1); status.state=6;
   if(!identify()) { sensor_shutdown(); status.state=5; }
   else {
    status.stage=2;
    if(!tof_initialize() || status.fault) {
     if(!status.fault) status.fault=10;
     sensor_shutdown(); status.state=5;
    } else { status.initialized=1; status.timing_budget_us=33000;
     status.state=3; last_poll=status.tick_ms; }
   }
  }
  if(status.state==3u && (uint32_t)(status.tick_ms-last_poll)>=100u) {
   last_poll=status.tick_ms;
   if(!tof_sample()) { sensor_shutdown(); status.state=5; }
  }
 }
}
