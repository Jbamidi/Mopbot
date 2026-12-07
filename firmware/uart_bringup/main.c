/* Custom Mopbot STM32G071RBT6, J4 USART2 only. All actuators disabled. */
#include <stdint.h>
#define R(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define A 0x50000000u
#define C 0x50000800u
#define D 0x50000C00u
#define UART(o) R(0x40004400u+(o))
typedef struct {
 uint32_t magic,tick_ms,fault,outputs_ok,baud,tx_bytes,rx_bytes,rx_lines;
 uint32_t pings,rx_errors,last_rx,sequence,tx_timeouts,overflows,last_line_length,reserved;
} Status;
__attribute__((section(".bringup"),used)) volatile Status status;
static volatile unsigned head,tail;
static uint8_t ring[256];
static char line[64];
static unsigned length,discard;
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
void SysTick_Handler(void) { ++status.tick_ms; }
void USART2_IRQHandler(void) {
 uint32_t f=UART(0x1C);
 if(f&15u) { UART(0x20)=15u; ++status.rx_errors; }
 if(f&32u) {
  uint8_t c=(uint8_t)UART(0x24); ++status.rx_bytes; status.last_rx=c;
  unsigned n=(head+1)&255u;
  if(n==tail) ++status.overflows;
  else { ring[head]=c; head=n; }
 }
}
__attribute__((section(".isr_vector"),used)) const uintptr_t vectors[48]={
 [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,
 [2 ... 14]=(uintptr_t)Default_Handler,[15]=(uintptr_t)SysTick_Handler,
 [16 ... 43]=(uintptr_t)Default_Handler,[44]=(uintptr_t)USART2_IRQHandler,
 [45 ... 47]=(uintptr_t)Default_Handler
};
static void low(unsigned p,unsigned pin,unsigned od) {
 R(p+0x18)=1u<<(pin+16); R(p+4)=(R(p+4)&~(1u<<pin))|(od<<pin);
 R(p+12)&=~(3u<<(2*pin)); R(p)=(R(p)&~(3u<<(2*pin)))|(1u<<(2*pin));
}
void outputs_off(void) {
 R(C+0x18)=0x1F03u<<16; R(A+0x18)=0x700u<<16; R(D+0x18)=3u<<16;
}
void guard(void) {
 unsigned bad=(R(A+0x14)&0x700u)|(R(C+0x14)&0x1F03u)|(R(D+0x14)&3u);
 status.outputs_ok=!bad;
 if(bad) { status.fault=2; outputs_off(); }
}
void Default_Handler(void) { outputs_off(); status.fault=1; for(;;) __asm volatile("nop"); }
void initialize(void) {
 volatile uint32_t *word=(volatile uint32_t *)&status;
 for(unsigned i=0;i<16;++i) word[i]=0;
 R(0x40021034)|=13; (void)R(0x40021034);
 low(C,8,0); low(A,8,0); low(A,9,0); low(A,10,0); low(D,0,0); low(D,1,0);
 low(C,12,0); low(C,0,0); low(C,1,0);
 low(C,9,1); low(C,10,1); low(C,11,1);
 R(0x40021040)|=1; R(0x40010000)|=(1u<<9)|(1u<<10);
 R(0x4002103C)|=1u<<17; /* USART2 peripheral clock, HSI16/PCLK16 reset clock. */
 for(unsigned pin=5;pin<=6;++pin) {
  R(D+0x18)=1u<<pin; R(D+4)&=~(1u<<pin); R(D+12)&=~(3u<<(2*pin));
  R(D+0x20)&=~(15u<<(4*pin)); R(D)=(R(D)&~(3u<<(2*pin)))|(2u<<(2*pin));
 }
 UART(0)=0; UART(4)=0; UART(8)=0; UART(12)=139; UART(0x20)=15;
 UART(0)=1u|4u|8u|32u; /* UE, RE, TE, RXNE interrupt. 115200 8N1. */
 R(0xE000E100)=1u<<28;
 R(0xE000E010)=0; R(0xE000E014)=15999; R(0xE000E018)=0; R(0xE000E010)=7;
 status.magic=0x4D4F5055; status.baud=115200; guard();
}
int send_char(char c) {
 uint32_t start=status.tick_ms;
 while(!(UART(0x1C)&128u)) if(status.tick_ms-start>=10) { ++status.tx_timeouts; return 0; }
 UART(0x28)=(uint8_t)c; ++status.tx_bytes; return 1;
}
static void text(const char *p) { while(*p) { if(!send_char(*p++)) break; } }
static void number(uint32_t v) {
 char d[10]; unsigned n=0;
 do { d[n++]=(char)('0'+v%10); v/=10; } while(v);
 while(n) send_char(d[--n]);
}
void report(void) {
 text("TICK seq="); number(++status.sequence); text(" ms="); number(status.tick_ms);
 text(" rx="); number(status.rx_bytes); text(" lines="); number(status.rx_lines);
 text(" errors="); number(status.rx_errors+status.overflows+status.tx_timeouts);
 text(status.fault?" outputs=FAULT\r\n":" outputs=OFF\r\n");
}
void receive_byte(uint8_t c) {
 if(c=='\r') return;
 if(c!='\n') {
  if(c<32 || c>126) { discard=1; return; }
  if(length>=sizeof(line)-1) { discard=1; return; }
  if(!discard) line[length++]=(char)c;
  return;
 }
 ++status.rx_lines; status.last_line_length=length;
 if(discard) { ++status.rx_errors; text("ERROR line too long or non-ASCII\r\n"); }
 else {
  line[length]=0;
  if(length>=4 && line[0]=='P' && line[1]=='I' && line[2]=='N' && line[3]=='G' && (length==4 || line[4]==' ')) {
   ++status.pings; text("PONG"); text(line+4); text("\r\n");
  } else if(length==6 && line[0]=='S' && line[1]=='T' && line[2]=='A' && line[3]=='T' && line[4]=='U' && line[5]=='S') report();
  else if(length) { text("ECHO "); text(line); text("\r\n"); }
 }
 length=discard=0;
}
void service(void) {
 guard();
 for(unsigned i=0;i<128 && tail!=head;++i) { uint8_t c=ring[tail]; tail=(tail+1)&255u; receive_byte(c); }
}
void Reset_Handler(void) {
 __asm volatile("cpsid i");
 uint32_t *s=&_sidata;
 for(uint32_t *d=&_sdata;d<&_edata;) *d++=*s++;
 for(uint32_t *d=&_sbss;d<&_ebss;) *d++=0;
 initialize(); __asm volatile("cpsie i");
 text("MOPBOT_UART_TEST READY baud=115200 outputs=OFF\r\n");
 uint32_t last=0;
 for(;;) { service(); if(status.tick_ms-last>=1000) { last=status.tick_ms; report(); } }
}
