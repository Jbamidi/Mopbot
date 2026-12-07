/* Custom STM32G071RBT6 Mopbot. Dry-contact GPIO test only, no actuation.
 * External 10k pullups and 1k/100nF input filters. No internal pulls.
 * Active low; 20ms software debounce for press and release. */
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
struct status_block {
 uint32_t magic,tick_ms,fault,outputs_ok;
 uint32_t position,port_letter,pin,stage;
 uint32_t command,state,raw_level,debounced_level;
 uint32_t pressed,press_count,release_count,raw_edges;
 uint32_t candidate,candidate_since,last_press_tick,last_release_tick;
 uint32_t held_ms,sequence,samples,raw_levels;
 uint32_t armed,stable_valid,press_active,debounce_ms;
 uint32_t sample_period_ms,started_tick,last_event,reserved;
};
__attribute__((section(".bringup"),used)) volatile struct status_block status;
_Static_assert(sizeof(struct status_block)==128,"status layout");
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
__attribute__((section(".isr_vector"),used)) const uintptr_t vectors[48]={
 [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,[2 ... 47]=(uintptr_t)Default_Handler
};
static void output_low(uint32_t p,unsigned n,unsigned od) {
 BSRR(p)=1u<<(n+16);
 TYPE(p)=(TYPE(p)&~(1u<<n))|(od<<n);
 PULL(p)&=~(3u<<(2*n));
 MODE(p)=(MODE(p)&~(3u<<(2*n)))|(1u<<(2*n));
}
static void input(uint32_t p,unsigned n) {
 MODE(p)&=~(3u<<(2*n)); PULL(p)&=~(3u<<(2*n));
}
static void all_off(void) {
 BSRR(C)=0x1F03u<<16; BSRR(A)=0x700u<<16; BSRR(D)=3u<<16;
}
void Default_Handler(void) {
 all_off(); status.fault=1; status.state=5;
 for(;;) __asm volatile("nop");
}
static void poll_tick(void) { if(SYST_CSR&(1u<<16)) ++status.tick_ms; }
static unsigned raw(void) { return (IDR(SWITCH_PORT)>>SWITCH_PIN)&1u; }
static unsigned safe_outputs(void) {
 unsigned bad=(ODR(A)&0x700u)|(ODR(D)&3u)|(ODR(C)&0x1F03u);
 for(unsigned n=8;n<=10;++n) bad|=((MODE(A)>>(2*n))&3u)^1u;
 for(unsigned n=0;n<=1;++n) {
  bad|=((MODE(D)>>(2*n))&3u)^1u;
  bad|=((MODE(C)>>(2*n))&3u)^1u;
 }
 for(unsigned n=8;n<=12;++n) bad|=((MODE(C)>>(2*n))&3u)^1u;
 /* All three switch inputs remain inputs, with no internal pulls. */
 bad|=MODE(C)&((3u<<4)|(3u<<6));
 bad|=PULL(C)&((3u<<4)|(3u<<6));
 bad|=MODE(D)&(3u<<18); bad|=PULL(D)&(3u<<18);
 return !bad;
}
__attribute__((noinline,noclone)) void sample_input(uint32_t now) {
 unsigned level=raw();
 ++status.sequence;
 ++status.samples;
 if(level!=status.candidate) {
  status.candidate=level; status.candidate_since=now; ++status.raw_edges;
 }
 if((uint32_t)(now-status.candidate_since)>=20u) {
  if(!status.stable_valid || level!=status.debounced_level) {
   status.debounced_level=level; status.stable_valid=1;
   status.pressed=!level;
   if(level) {
    if(status.press_active) {
     ++status.release_count; status.last_release_tick=now;
     status.held_ms=(uint32_t)(now-status.last_press_tick);
     status.last_event=2; status.press_active=0;
    }
    status.armed=1;
   } else if(status.armed) {
    ++status.press_count; status.last_press_tick=now;
    status.held_ms=0; status.last_event=1; status.press_active=1;
   }
  }
 }
 if(status.press_active) status.held_ms=(uint32_t)(now-status.last_press_tick);
 status.stage=!status.armed?1u:(status.press_active?3u:2u);
 ++status.sequence;
}
void Reset_Handler(void) {
 __asm volatile("cpsid i");
 uint32_t *src=&_sidata;
 for(uint32_t *dst=&_sdata;dst<&_edata;) *dst++=*src++;
 for(uint32_t *dst=&_sbss;dst<&_ebss;) *dst++=0;
 volatile uint32_t *words=(volatile uint32_t *)&status;
 for(unsigned i=0;i<32;++i) words[i]=0;
 RCC_IOPENR|=15u; (void)RCC_IOPENR;
 output_low(C,8,0); output_low(A,8,0); output_low(A,9,0); output_low(A,10,0);
 output_low(D,0,0); output_low(D,1,0); output_low(C,12,0);
 output_low(C,9,1); output_low(C,10,1); output_low(C,11,1);
 output_low(C,0,0); output_low(C,1,0);
 input(C,2); input(C,3); input(D,9);
 input(C,6); input(C,7);
 input(B,0); input(B,1); input(B,5);
 input(B,8); input(B,9); input(B,10); input(B,11);
 MODE(A)|=(3u<<4)|(3u<<6); PULL(A)&=~((3u<<4)|(3u<<6));
 RCC_APBENR2|=1u; (void)RCC_APBENR2;
 REG(0x40010000u)|=(1u<<9)|(1u<<10);
 SYST_CSR=0; SYST_RVR=15999; SYST_CVR=0; SYST_CSR=5;
 status.magic=SWITCH_MAGIC; status.position=SWITCH_POSITION;
 status.port_letter=SWITCH_PORT_LETTER; status.pin=SWITCH_PIN;
 status.debounce_ms=20; status.sample_period_ms=1; status.state=1;
 uint32_t last_sample=0;
 for(;;) {
  poll_tick(); status.outputs_ok=safe_outputs();
  status.raw_level=raw();
  status.raw_levels=((IDR(C)>>2)&3u)|(((IDR(D)>>9)&1u)<<2);
  if(!status.outputs_ok) { all_off(); status.fault=2; status.state=5; }
  if(status.command==3u && !status.fault) { all_off(); status.state=4; }
  if(status.state==1u && status.command==1u && !status.fault) status.state=2;
  if(status.state==2u && status.command==2u && !status.fault) {
   unsigned level=raw();
   status.candidate=level; status.debounced_level=level;
   status.candidate_since=status.tick_ms; status.pressed=!level;
   status.armed=0; status.stable_valid=0; status.stage=1;
   status.started_tick=status.tick_ms; last_sample=status.tick_ms;
   status.state=3;
  }
  if(status.state==3u && (uint32_t)(status.tick_ms-last_sample)>=1u) {
   last_sample=status.tick_ms; sample_input(last_sample);
  }
 }
}
