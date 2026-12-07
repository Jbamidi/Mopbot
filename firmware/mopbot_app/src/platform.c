#include "app.h"
#define R(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define A 0x50000000u
#define B 0x50000400u
#define C 0x50000800u
#define D 0x50000C00u
#define MODE(p) R((p)+0x00)
#define TYPE(p) R((p)+0x04)
#define PULL(p) R((p)+0x0C)
#define IDR(p) R((p)+0x10)
#define ODR(p) R((p)+0x14)
#define BS(p) R((p)+0x18)
#define AFRL(p) R((p)+0x20)
#define AFRH(p) R((p)+0x24)
#define TIM1(o) R(0x40012C00u+(o))
#define TIM2(o) R(0x40000000u+(o))
#define TIM3(o) R(0x40000400u+(o))
#define UART(o) R(0x40004400u+(o))
#define ADC(o) R(0x40012400u+(o))
#define IWDG(o) R(0x40003000u+(o))
#define I2C(b,o) R(((b)?0x40005800u:0x40005400u)+(o))
volatile uint32_t clock_ms;
static volatile unsigned rh,rt,th,tt;
static uint8_t rx[256],tx[2048];
static uint32_t wake_tick;
static int previous_sign[2];
static unsigned adc_phase,button_candidate,button_stable;
static uint32_t adc_tick,cliff_phase_tick,buttons_since[3];
static uint32_t encoder_previous[2],encoder_tick;
static int32_t enc_total[2];
static void output(unsigned p,unsigned n,unsigned od) {
 BS(p)=1u<<(n+16); TYPE(p)=(TYPE(p)&~(1u<<n))|(od<<n);
 PULL(p)&=~(3u<<(2*n)); MODE(p)=(MODE(p)&~(3u<<(2*n)))|(1u<<(2*n));
}
static void input(unsigned p,unsigned n) { MODE(p)&=~(3u<<(2*n)); PULL(p)&=~(3u<<(2*n)); }
static void analog(unsigned p,unsigned n) { MODE(p)|=3u<<(2*n); PULL(p)&=~(3u<<(2*n)); }
static void alternate(unsigned p,unsigned n,unsigned af,unsigned od) {
 BS(p)=1u<<n; TYPE(p)=(TYPE(p)&~(1u<<n))|(od<<n); PULL(p)&=~(3u<<(2*n));
 if(n<8) AFRL(p)=(AFRL(p)&~(15u<<(4*n)))|(af<<(4*n));
 else AFRH(p)=(AFRH(p)&~(15u<<(4*(n-8))))|(af<<(4*(n-8)));
 MODE(p)=(MODE(p)&~(3u<<(2*n)))|(2u<<(2*n));
}
uint32_t platform_now(void) { return clock_ms; }
void platform_stop(void) {
 BS(C)=1u<<24; /* Shared sleep FIRST. Pump and both wheels. */
 TIM1(0x44)=0; TIM1(0x34)=0; TIM1(0x38)=0; TIM1(0x3C)=0;
 app.active=0;
}
static uint32_t irq_lock(void) {
 uint32_t p; __asm volatile("mrs %0, primask\ncpsid i":"=r"(p)::"memory"); return p;
}
static void irq_unlock(uint32_t p) { __asm volatile("msr primask, %0"::"r"(p):"memory"); }
void platform_apply(int32_t l,int32_t r,int32_t pump) {
 uint32_t saved=irq_lock();
 if(app.fault || !app.heartbeat_seen || clock_ms-app.heartbeat_tick>750 || app.stop_request ||
    (app.state!=CLEAN && app.state!=TURN && app.state!=MANUAL)) { platform_stop(); irq_unlock(saved); return; }
 if(!l && !r && !pump) { platform_stop(); irq_unlock(saved); return; }
 int32_t v[2]={l*cfg.left_motor_sign,r*cfg.right_motor_sign};
 int signs[2]={v[0]>=0?1:-1,v[1]>=0?1:-1};
 if((l && signs[0]!=previous_sign[0]) || (r && signs[1]!=previous_sign[1])) platform_stop();
 for(unsigned i=0;i<2;++i) {
  previous_sign[i]=signs[i]; BS(D)=1u<<(i+(signs[i]>0?0:16));
 }
 if(!app.active) {
  TIM1(0x34)=TIM1(0x38)=TIM1(0x3C)=0;
  BS(C)=1u<<8; app.active=1; wake_tick=clock_ms;
 }
 app.control_tick=clock_ms;
 if(clock_ms-wake_tick>=5) {
  TIM1(0x34)=(uint32_t)(v[0]<0?-v[0]:v[0])*800u/1000u;
  TIM1(0x38)=(uint32_t)(v[1]<0?-v[1]:v[1])*800u/1000u;
  TIM1(0x3C)=(uint32_t)pump*800u/1000u;
  TIM1(0x44)=1u<<15;
 }
 irq_unlock(saved);
}
void SysTick_Handler(void) {
 ++clock_ms;
 if(!app.active) return;
 uint32_t bits=0;
 if(clock_ms-app.heartbeat_tick>750) bits|=F_LINK;
 if(clock_ms-app.control_tick>150) bits|=F_CONTROL;
 if(clock_ms-wake_tick>=5 && (!(IDR(B)&(1u<<13)) || !(IDR(D)&(1u<<4)) || !(IDR(D)&(1u<<8)))) bits|=F_DRIVER;
 unsigned bump=((~IDR(C))>>2)&3u;
 if(bump) { app.bumper_latched|=bump; platform_stop(); }
 if(app.start_armed && !(IDR(D)&(1u<<9))) { app.start_armed=0; app.stop_request=1; platform_stop(); }
 if(bits) { app.fault|=bits; platform_stop(); }
}
void USART2_IRQHandler(void) {
 uint32_t f=UART(0x1C);
 if(f&15u) { UART(0x20)=15u; ++app.rx_errors; if(app.active) { app.fault|=F_RX; platform_stop(); } }
 if(f&(1u<<5)) {
  uint8_t c=(uint8_t)UART(0x24);
  if(c==0x18) { app.stop_request=1; platform_stop(); }
  unsigned n=(rh+1)&255;
  if(n==rt) { ++app.rx_errors; if(app.active) { app.fault|=F_RX; platform_stop(); } }
  else { rx[rh]=c; rh=n; }
 }
 if((UART(0)&(1u<<7)) && (f&(1u<<7))) {
  if(tt!=th) { UART(0x28)=tx[tt]; tt=(tt+1)&2047; }
  else UART(0)&=~(1u<<7);
 }
}
int uart_read(void) { if(rt==rh) return -1; uint8_t c=rx[rt]; rt=(rt+1)&255; return c; }
int uart_send(const char *p,unsigned n) {
 uint32_t saved=irq_lock(); unsigned free=(tt-th-1)&2047;
 if(n>free) { ++app.tx_drops; irq_unlock(saved); return 0; }
 for(unsigned i=0;i<n;++i) { tx[th]=(uint8_t)p[i]; th=(th+1)&2047; }
 UART(0)|=1u<<7; irq_unlock(saved); return 1;
}
void platform_watchdog(void) { IWDG(0)=0xAAAA; }
void platform_background(void) {
 protocol_poll();
 if(app.state==BOOT) {
  platform_watchdog();
  if(clock_ms-app.last_telemetry>=100) { app.last_telemetry=clock_ms; protocol_telemetry(); }
 }
}
void platform_delay(uint32_t n) { uint32_t t=clock_ms; while(clock_ms-t<n) platform_background(); }
static int wait_adc(unsigned bits,unsigned high) {
 uint32_t t=clock_ms;
 while(((ADC(0)&bits)!=0)!=high) if(clock_ms-t>3) return 0;
 return 1;
}
static int adc_init(void) {
 R(0x40021040)|=1u<<20; R(0x40021030)|=1u<<20; R(0x40021030)&=~(1u<<20);
 ADC(4)=0; ADC(0x0C)=0; ADC(0x10)=2u<<30; ADC(0x14)=7;
 ADC(8)=1u<<28; platform_delay(1); ADC(8)|=1u<<31;
 uint32_t t=clock_ms; while(ADC(8)&(1u<<31)) if(clock_ms-t>20) return 0;
 platform_delay(1); ADC(0)=1; ADC(8)|=1;
 if(!wait_adc(1,1)) return 0;
 ADC(0)=1u<<13; ADC(0x28)=(1u<<2)|(1u<<3)|(1u<<5)|(1u<<16)|(1u<<17)|(1u<<18);
 return wait_adc(1u<<13,1);
}
void platform_adc_task(void) {
 uint32_t now=clock_ms; if(now-adc_tick<5) return; adc_tick=now;
 int32_t values[6]; ADC(0)=0x1C; ADC(8)|=4;
 for(unsigned i=0;i<6;++i) {
  if(!wait_adc(4,1) || (ADC(0)&16)) { sensors.adc_ok=0; control_fault(F_ADC); return; }
  values[i]=(int32_t)(ADC(0x40)&4095);
 }
 if(!(ADC(0)&8)) { sensors.adc_ok=0; control_fault(F_ADC); return; }
 for(unsigned i=0;i<6;++i) sensors.adc[i]=values[i];
 sensors.adc_tick=now; sensors.adc_ok=1;
 int32_t battery=values[3]*cfg.reference_mv/4095*11;
 sensors.battery_mv=sensors.battery_mv?(sensors.battery_mv*7+battery)/8:battery;
 sensors.current_ma[0]=values[2]*cfg.reference_mv/4095*1000/1500;
 sensors.current_ma[1]=values[4]*cfg.reference_mv/4095*1000/1500;
 sensors.current_ma[2]=values[5]*cfg.reference_mv/4095*1000/2200;
 if(now-cliff_phase_tick<10) return;
 cliff_phase_tick=now;
 if(adc_phase) {
  for(unsigned i=0;i<2;++i) {
   sensors.cliff_on[i]=values[i]; sensors.cliff_delta[i]=sensors.cliff_off[i]-values[i];
   if(app.state==CALIBRATING) app.cal_sum[i]+=sensors.cliff_delta[i];
  }
  if(app.state==CALIBRATING) ++app.cal_count;
  sensors.cliff_tick=now; sensors.cliff_ok=1; BS(C)=3u<<16;
 } else {
  sensors.cliff_off[0]=values[0]; sensors.cliff_off[1]=values[1]; BS(C)=3;
 }
 adc_phase^=1;
}
void platform_inputs_task(void) {
 unsigned raw=(((~IDR(C))>>2)&3u)|((((~IDR(D))>>9)&1u)<<2);
 uint32_t now=clock_ms;
 for(unsigned i=0;i<3;++i) {
  unsigned bit=1u<<i;
  if((raw&bit)!=(button_candidate&bit)) { button_candidate^=bit; buttons_since[i]=now; }
  if(now-buttons_since[i]>=20) button_stable=(button_stable&~bit)|(raw&bit);
 }
 sensors.bumper=button_stable&3; sensors.start=(button_stable>>2)&1;
 sensors.start_raw=(raw>>2)&1;
 sensors.fault_pins=((IDR(B)>>13)&1)|(((IDR(D)>>4)&1)<<1)|(((IDR(D)>>8)&1)<<2);
}
void platform_encoder_task(void) {
 uint32_t now=clock_ms,dt=now-encoder_tick; if(dt<20) return; encoder_tick=now;
 uint32_t raw[2]={TIM2(0x24),TIM3(0x24)&65535};
 for(unsigned i=0;i<2;++i) {
  int32_t delta=i?(int16_t)(raw[i]-encoder_previous[i]):(int32_t)(raw[i]-encoder_previous[i]);
  encoder_previous[i]=raw[i]; delta*=i?cfg.right_encoder_sign:cfg.left_encoder_sign;
  enc_total[i]=(int32_t)((uint32_t)enc_total[i]+(uint32_t)delta);
  sensors.encoder[i]=enc_total[i];
  int32_t velocity=(int32_t)((int64_t)delta*cfg.wheel_um*314159/(100000LL*cfg.cpr*dt));
  sensors.speed[i]=(sensors.speed[i]*2+velocity)/3;
 }
}
static int i2c_wait(unsigned bus,uint32_t flag) {
 uint32_t t=clock_ms;
 for(;;) {
  uint32_t f=I2C(bus,0x18);
  if(f&0x710u) return 0; /* NACK/BERR/ARLO/OVR */
  if(f&flag) return 1;
  if(clock_ms-t>=5) return 0;
  platform_background();
 }
}
static int i2c_error(unsigned bus) {
 I2C(bus,4)|=1u<<14; I2C(bus,0x1C)=0x73F;
 if(app.state!=BOOT) control_fault(bus?F_TOF:(F_IMU|F_MAG));
 return 0;
}
int bus_write(unsigned bus,unsigned address,uint8_t reg,const uint8_t *p,unsigned n) {
 if(n>63 || address>127) return 0;
 I2C(bus,0x1C)=0x73F;
 I2C(bus,4)=(address<<1)|((n+1)<<16)|(1u<<25)|(1u<<13);
 if(!i2c_wait(bus,2)) return i2c_error(bus);
 I2C(bus,0x28)=reg;
 for(unsigned i=0;i<n;++i) { if(!i2c_wait(bus,2)) return i2c_error(bus); I2C(bus,0x28)=p[i]; }
 if(!i2c_wait(bus,0x20)) return i2c_error(bus);
 I2C(bus,0x1C)=0x20; return 1;
}
int bus_read(unsigned bus,unsigned address,uint8_t reg,uint8_t *p,unsigned n) {
 if(!n || n>64 || address>127) return 0;
 I2C(bus,0x1C)=0x73F;
 I2C(bus,4)=(address<<1)|(1u<<16)|(1u<<13);
 if(!i2c_wait(bus,2)) return i2c_error(bus);
 I2C(bus,0x28)=reg;
 if(!i2c_wait(bus,0x40)) return i2c_error(bus);
 I2C(bus,4)=(address<<1)|(1u<<10)|(n<<16)|(1u<<25)|(1u<<13);
 for(unsigned i=0;i<n;++i) { if(!i2c_wait(bus,4)) return i2c_error(bus); p[i]=(uint8_t)I2C(bus,0x24); }
 if(!i2c_wait(bus,0x20)) return i2c_error(bus);
 I2C(bus,0x1C)=0x20; return 1;
}
void platform_init(void) {
 R(0x40021034)|=15; (void)R(0x40021034);
 output(C,8,0); output(A,8,0); output(A,9,0); output(A,10,0);
 output(D,0,0); output(D,1,0); output(C,12,0);
 output(C,0,0); output(C,1,0);
 output(C,9,1); output(C,10,1); output(C,11,1);
 input(C,2); input(C,3); input(D,9); input(B,13); input(D,4); input(D,8);
 input(C,6); input(C,7); input(B,0); input(B,1); input(B,5);
 input(B,8); input(B,9);
 analog(A,2); analog(A,3); analog(A,5); analog(B,12); analog(C,4); analog(C,5);
 R(0x40021040)|=1u|(1u<<11); R(0x40010000)|=(1u<<9)|(1u<<10);
 /* 20kHz TIM1 CH1/2/3, initially MOE disabled and compares zero. */
 TIM1(0)=0; TIM1(0x44)=0; TIM1(0x28)=0; TIM1(0x2C)=799;
 TIM1(0x18)=0x6868; TIM1(0x1C)=0x68; TIM1(0x34)=TIM1(0x38)=TIM1(0x3C)=0;
 TIM1(0x20)=0x111; TIM1(0x14)=1; TIM1(0)=0x81;
 alternate(A,8,2,0); alternate(A,9,2,0); alternate(A,10,2,0);
 alternate(A,0,2,0); alternate(A,1,2,0); alternate(A,6,1,0); alternate(A,7,1,0);
 R(0x4002103C)|=3u|(1u<<17)|(1u<<21)|(1u<<22)|(1u<<27);
 TIM2(0)=0; TIM2(0x28)=0; TIM2(0x2C)=0xFFFFFFFF; TIM2(0x18)=0x5151;
 TIM2(8)=3; TIM2(0x14)=1; TIM2(0x24)=0; TIM2(0x20)=0x11; TIM2(0)=1;
 TIM3(0)=0; TIM3(0x28)=0; TIM3(0x2C)=65535; TIM3(0x18)=0x5151;
 TIM3(8)=3; TIM3(0x14)=1; TIM3(0x24)=0; TIM3(0x20)=0x11; TIM3(0)=1;
 alternate(D,5,0,0); alternate(D,6,0,0);
 UART(0)=0; UART(0x0C)=139; UART(0)=1u|(1u<<2)|(1u<<3)|(1u<<5);
 R(0xE000E100)=1u<<28; /* USART2 IRQ28 */
 R(0xE000E41C)=0; /* highest priority UART IRQ */
 R(0xE000ED20)=(R(0xE000ED20)&0x00FFFFFFu)|0x80000000u; /* SysTick lower priority */
 R(0xE000E010)=0; R(0xE000E014)=15999; R(0xE000E018)=0; R(0xE000E010)=7;
 R(0x40015808)&=~(1u<<12); /* IWDG not frozen by debug */
 IWDG(0)=0xCCCC; IWDG(0)=0x5555; IWDG(4)=4; IWDG(8)=1023;
 __asm volatile("cpsie i");
 for(unsigned b=0;b<2;++b) { I2C(b,0)=0; I2C(b,0x10)=0x00303D5B; I2C(b,0)=1; }
 alternate(B,10,6,1); alternate(B,11,6,1);
 if(!adc_init()) control_fault(F_ADC);
 button_candidate=button_stable=(((~IDR(C))>>2)&3u)|((((~IDR(D))>>9)&1u)<<2);
 for(unsigned i=0;i<3;++i) buttons_since[i]=clock_ms;
 sensors.bumper=button_stable&3; sensors.start=sensors.start_raw=(button_stable>>2)&1;
}
void local_bus_enable(void) { alternate(B,8,6,1); alternate(B,9,6,1); }
void local_power(unsigned on) {
 if(!on) { input(B,8); input(B,9); }
 BS(C)=1u<<(on?12:28);
}
void tof_shutdown(unsigned i,unsigned release) { BS(C)=1u<<(9+i+(release?0:16)); }
