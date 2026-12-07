/* Custom Mopbot STM32G071RBT6 only. QTRX-HD-01A diagnostics, no actuation.
 * Reset HSI16 clock, ADC synchronous HCLK/4, 12-bit, 160.5-cycle acquisition.
 * Register definitions checked against ST stm32g071xx.h and LL ADC header. */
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
#define ODR(p) REG((p)+0x14u)
#define BSRR(p) REG((p)+0x18u)
#define RCC_IOPENR REG(0x40021034u)
#define RCC_APBRSTR2 REG(0x40021030u)
#define RCC_APBENR2 REG(0x40021040u)
#define SYST_CSR REG(0xE000E010u)
#define SYST_RVR REG(0xE000E014u)
#define SYST_CVR REG(0xE000E018u)
#define ADC_ISR REG(0x40012400u)
#define ADC_IER REG(0x40012404u)
#define ADC_CR REG(0x40012408u)
#define ADC_CFGR1 REG(0x4001240Cu)
#define ADC_CFGR2 REG(0x40012410u)
#define ADC_SMPR REG(0x40012414u)
#define ADC_CHSELR REG(0x40012428u)
#define ADC_DR REG(0x40012440u)
#define ADC_CALFACT REG(0x400124B4u)
struct status_block {
 uint32_t magic,tick_ms,fault,outputs_ok;
 uint32_t channel,control_pin,position,stage;
 uint32_t command,state,emitter_on,adc_ready;
 uint32_t off_mean,on_mean;
 int32_t delta_off_minus_on;
 uint32_t samples,off_min,off_max,on_min,on_max;
 uint32_t sequence,sample_tick,last_adc,conversions;
 uint32_t adc_isr,adc_cr,calibration_factor,channel_mask;
 uint32_t off_settle_ms,on_settle_ms,average_count,pair_interval_ms;
};
__attribute__((section(".bringup"),used)) volatile struct status_block status;
_Static_assert(sizeof(struct status_block)==128,"status layout");
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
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
static void emitters_off(void) { BSRR(C)=3u<<16; status.emitter_on=0; }
static void poll_tick(void) { if(SYST_CSR&(1u<<16)) ++status.tick_ms; }
static void wait_ms(uint32_t n) {
 uint32_t start=status.tick_ms;
 while((uint32_t)(status.tick_ms-start)<n) poll_tick();
}
void Default_Handler(void) {
 BSRR(C)=0x1F03u<<16; BSRR(A)=0x700u<<16; BSRR(D)=3u<<16;
 emitters_off(); status.fault=1; status.state=5;
 for(;;) __asm volatile("nop");
}
static unsigned wait_bits(volatile uint32_t *reg,uint32_t mask,unsigned set,unsigned fault) {
 uint32_t start=status.tick_ms;
 for(;;) {
  if(((*reg&mask)!=0)==set) return 1;
  if((uint32_t)(status.tick_ms-start)>=20u) { status.fault=fault; return 0; }
  poll_tick();
 }
}
__attribute__((noinline,noclone)) unsigned initialize_adc(void) {
 status.stage=1;
 RCC_APBENR2|=1u<<20; (void)RCC_APBENR2;
 RCC_APBRSTR2|=1u<<20; RCC_APBRSTR2&=~(1u<<20);
 ADC_IER=0;
 ADC_CFGR1=0; /* 12-bit, right aligned, single conversion, CHSELR bitmask mode */
 ADC_CFGR2=2u<<30; /* synchronous HCLK/4 = 4MHz with reset HSI16 */
 ADC_SMPR=7u; /* all channels use SMP1=160.5 cycles; SMPSEL bits clear */
 ADC_CR=1u<<28; /* ADVREGEN */
 wait_ms(1); /* exceeds ST's 20us regulator stabilization requirement */
 ADC_CR|=1u<<31; /* ADCAL, ADC disabled */
 if(!wait_bits(&ADC_CR,1u<<31,0,3)) return 0;
 status.calibration_factor=ADC_CALFACT&0x7Fu;
 wait_ms(1); /* exceeds 2 ADC cycles before ADEN */
 ADC_ISR=1u; /* clear ADRDY, write-one-to-clear */
 ADC_CR|=1u; /* ADEN */
 if(!wait_bits(&ADC_ISR,1u,1,4)) return 0;
 ADC_ISR=1u<<13; /* clear CCRDY before channel change */
 ADC_CHSELR=1u<<CLIFF_ADC_CHANNEL;
 if(!wait_bits(&ADC_ISR,1u<<13,1,5)) return 0;
 status.channel_mask=ADC_CHSELR;
 status.adc_ready=1; return 1;
}
__attribute__((noinline,noclone)) unsigned adc_sample(uint32_t *value) {
 ADC_ISR=(1u<<2)|(1u<<3)|(1u<<4); /* EOC/EOS/OVR W1C */
 ADC_CR|=1u<<2; /* ADSTART */
 if(!wait_bits(&ADC_ISR,1u<<2,1,6)) return 0;
 if(ADC_ISR&(1u<<4)) { status.fault=7; return 0; }
 *value=ADC_DR&0xFFFu;
 status.last_adc=*value; ++status.conversions;
 return 1;
}
static unsigned average(uint32_t *mean,uint32_t *minimum,uint32_t *maximum) {
 uint32_t value=0,sum=0,lo=4095,hi=0;
 for(unsigned n=0;n<16;++n) {
  if(!adc_sample(&value)) return 0;
  sum+=value; if(value<lo) lo=value; if(value>hi) hi=value;
 }
 *mean=(sum+8u)/16u; *minimum=lo; *maximum=hi; return 1;
}
__attribute__((noinline,noclone)) unsigned sample_pair(void) {
 uint32_t off,offlo,offhi,on,onlo,onhi;
 emitters_off(); status.stage=2; wait_ms(10);
 if(!average(&off,&offlo,&offhi)) return 0;
 BSRR(C)=1u<<CLIFF_CTRL_PIN; status.emitter_on=1;
 status.stage=3; wait_ms(10);
 if(!average(&on,&onlo,&onhi)) { emitters_off(); return 0; }
 emitters_off();
 ++status.sequence;
 status.off_mean=off; status.on_mean=on;
 status.delta_off_minus_on=(int32_t)off-(int32_t)on;
 status.off_min=offlo; status.off_max=offhi; status.on_min=onlo; status.on_max=onhi;
 status.sample_tick=status.tick_ms; ++status.samples; ++status.sequence;
 status.stage=4; return 1;
}
static unsigned safe_outputs(void) {
 unsigned bad=(ODR(A)&0x700u)|(ODR(D)&3u)|(ODR(C)&0x1F00u);
 uint32_t expected=status.emitter_on?(1u<<CLIFF_CTRL_PIN):0u;
 bad|=(ODR(C)&3u)^expected;
 for(unsigned n=8;n<=10;++n) bad|=((MODE(A)>>(2*n))&3u)^1u;
 for(unsigned n=0;n<=1;++n) {
  bad|=((MODE(D)>>(2*n))&3u)^1u;
  bad|=((MODE(C)>>(2*n))&3u)^1u;
 }
 for(unsigned n=8;n<=12;++n) bad|=((MODE(C)>>(2*n))&3u)^1u;
 bad|=TYPE(C)&3u;
 bad|=((MODE(A)>>(2*CLIFF_ADC_CHANNEL))&3u)^3u;
 bad|=PULL(A)&(3u<<(2*CLIFF_ADC_CHANNEL));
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
 output(C,8,0,0); output(A,8,0,0); output(A,9,0,0); output(A,10,0,0);
 output(D,0,0,0); output(D,1,0,0); output(C,12,0,0);
 output(C,9,1,0); output(C,10,1,0); output(C,11,1,0);
 output(C,0,0,0); output(C,1,0,0);
 /* PA2/PA3 analog inputs without pulls; local/ToF I2C and INT pins input/no pull. */
 MODE(A)|=(3u<<4)|(3u<<6); PULL(A)&=~((3u<<4)|(3u<<6));
 MODE(B)&=~((3u<<0)|(3u<<2)|(3u<<10)|(0xFFu<<16));
 PULL(B)&=~((3u<<0)|(3u<<2)|(3u<<10)|(0xFFu<<16));
 MODE(C)&=~((3u<<12)|(3u<<14)); PULL(C)&=~((3u<<12)|(3u<<14));
 RCC_APBENR2|=1u; (void)RCC_APBENR2;
 REG(0x40010000u)|=(1u<<9)|(1u<<10);
 SYST_CSR=0; SYST_RVR=15999; SYST_CVR=0; SYST_CSR=5;
 status.magic=CLIFF_MAGIC; status.channel=CLIFF_ADC_CHANNEL;
 status.control_pin=CLIFF_CTRL_PIN; status.position=CLIFF_POSITION;
 status.off_settle_ms=10; status.on_settle_ms=10;
 status.average_count=16; status.pair_interval_ms=100; status.state=1;
 uint32_t last_pair=0;
 for(;;) {
  poll_tick(); status.outputs_ok=safe_outputs();
  if(!status.outputs_ok) {
   BSRR(C)=0x1F03u<<16; BSRR(A)=0x700u<<16; BSRR(D)=3u<<16;
   emitters_off(); status.fault=2; status.state=5;
  }
  if(status.command==3u && !status.fault) { emitters_off(); status.state=4; }
  if(status.state==1u && status.command==1u && !status.fault) {
   status.state=6;
   if(!initialize_adc()) { emitters_off(); status.state=5; }
   else { status.state=2; status.stage=0; }
  }
  if(status.state==2u && status.command==2u && !status.fault) {
   status.state=3; last_pair=status.tick_ms-100u;
  }
  if(status.state==3u && (uint32_t)(status.tick_ms-last_pair)>=100u) {
   last_pair=status.tick_ms;
   if(!sample_pair()) { emitters_off(); status.state=5; }
  }
  status.adc_isr=ADC_ISR; status.adc_cr=ADC_CR;
 }
}
