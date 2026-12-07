#include "app.h"
extern uint32_t _estack,_sidata,_sdata,_edata,_sbss,_ebss;
void Reset_Handler(void) __attribute__((noreturn));
void Default_Handler(void) __attribute__((noreturn));
void SysTick_Handler(void);
void USART2_IRQHandler(void);
__attribute__((section(".isr_vector"),used)) const uintptr_t vectors[48]={
 [0]=(uintptr_t)&_estack,[1]=(uintptr_t)Reset_Handler,[2 ... 14]=(uintptr_t)Default_Handler,
 [15]=(uintptr_t)SysTick_Handler,[16 ... 43]=(uintptr_t)Default_Handler,
 [44]=(uintptr_t)USART2_IRQHandler,[45 ... 47]=(uintptr_t)Default_Handler
};
void Default_Handler(void) {
 platform_stop(); app.fault|=F_CONTROL; app.state=FAULT;
 for(;;) __asm volatile("nop"); /* IWDG restores boot-idle */
}
void Reset_Handler(void) {
 __asm volatile("cpsid i");
 uint32_t *src=&_sidata;
 for(uint32_t *dst=&_sdata;dst<&_edata;) *dst++=*src++;
 for(uint32_t *dst=&_sbss;dst<&_ebss;) *dst++=0;
 control_init(); platform_init();
 if(!app.fault && sensors_initialize()) app.state=IDLE;
 uint32_t control=0;
 for(;;) {
  protocol_poll();
  platform_inputs_task(); platform_encoder_task(); platform_adc_task();
  if(app.reinit_request) {
   app.reinit_request=0; platform_stop(); app.fault=0; app.state=BOOT;
   if(sensors_initialize()) { app.state=IDLE; app.config_pending=1; }
  }
  sensors_task();
  uint32_t now=platform_now(); sensors.now=now;
  if(now-control>=10) { control=now; control_step(now); }
  if(now-app.last_telemetry>=100) { app.last_telemetry=now; protocol_telemetry(); }
  if(app.config_pending) { app.config_pending=0; protocol_config(); }
  platform_watchdog();
 }
}
