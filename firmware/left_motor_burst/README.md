# Board C: left motor one-shot bring-up

Prepared 7 November 2026. STM32G071RBT6 / DRV8876 U5 only. U6/U7 absent.
First stage MUST be unloaded. This image supersedes the full-static unloaded image before any motor connection.

## Image and behavior

`build/mopbot_left_motor_burst.hex`, 1640 flash bytes, 64-byte status.
HEX SHA256: F5F8E042403C63DF17DC409FE0E6912CDA4D5FAA7DAD3D71ECCA0FA43FB98905.
Boot: all actuators asleep, PWM/direction low, command cleared. Sensors remain disabled.
Write 32-bit 1 at 0x20000020 exactly once. PH1 is set before common nSLEEP rises.
After 5 ms wake grace, nFAULT must be high. TIM1 CH1 drives PA8/TP20 at nominal
20 kHz, 20% duty (50 us period, 10 us high). After 400 ms PWM, sleep and PWM low.
No reverse or repeat until reset. Software timing uses HSI16/polled SysTick.
Independent watchdog starts before wake, /64 and reload1023: nominal2.048s,
approximately1.93--2.22s across datasheet LSI range. Not refreshed while waking/driving.
Debug freeze for IWDG/TIM1 is cleared, but do not halt or change debug settings during tests.
A watchdog reset clears command and returns asleep. Hardware watchdog timeout is NOT yet measured.
The 400ms burst is software-timed, NOT guaranteed if CPU stalls. Backup watchdog bounds that case.
No option-byte changes, no ADC current measurement, no calibrated encoder CPR/speed control.

## Status: read 0x20000000, size0x40, 32-bit

| Offset hex | Meaning |
|---|---|
|00|magic4D4F504D|
|04|tick ms|
|08|fault:0 OK,1 exception,2 output-register mismatch,3 nFAULT low,4 watchdog initialization|
|0C|register consistency1; not physical measurement|
|10|encoder count, wrapping32bit|
|14|encoder A/B|
|18|observed count changes, not exact edges|
|1C|TIM2 CR1|
|20|command1 retained|
|24|state1 ready,2 waking,3 PWM,4 done/asleep,5 fault|
|28|elapsed from wake request; normally405 after done|
|2C|current nFAULT high1/low0; fault code retains earlier low|
|30|wake count, max1|
|34|encoder count at command|
|38|duty per mille:200 during PWM,0 otherwise|
|3C|watchdog started1|

## First physical gate: motor disconnected

1. Power/USB off for wiring. J5 motor/encoder harness unplugged, pump unplugged,
   U6/U7 absent. Keep J2 switch-loop jumper as previously tested. No external3.3V source.
2. Input12.0V,50mA current limit, output off. Known working STLINK: shared ground,
   VAPP sense to J3-1, SWDIO/J3-2, GND/J3-3, SWCLK/J3-4, NRST/J3-5 if available;
   no probe power outputs connected. Use100kHz SWD, Normal/software reset to flash.
3. Program HEX with verification. Power cycle board with no command issued.
   Use Hot plug/software reset100kHz for status reads without halting.
4. Require magic4D4F504D, fault0, outputs_ok1, command0,state1,wake0,duty0.
   TP6-to-TP5 near previously established logic rail, TP20/TP23 near0V. Supply CV.
5. Scope x1/DC (set scope attenuation to x1 for user normal probe): ground clip ONLY TP5, tip TP20. Single acquisition rising edge
   around1.5V,10us/div,1V/div. Write command1 once at0x20000020.
   Expected waveform0V to logic rail,20kHz,20% high; stops after~400ms.
   Post-burst state4,fault0,outputs_ok1,wake1,duty0; TP20 andTP23 low.
6. To capture burst envelope, reset/power-cycle while still unloaded; verify ready,
   set100ms/div single acquisition, issue one command. Confirm400ms and no repeats.
   Optional second scope channel TP23, same TP5 ground, shows~405ms wake window.
   Never clip scope ground to either motor terminal.
7. Stop immediately for CC, unexpected heat/fault/rail change, PWM stuck or repeated.
   Physically cut input if outputs persist beyond1 second in this unloaded test;
   do not rely on an unverified watchdog. Report waveform and full status before motor connection.

## Next physical gate: raised motor after unloaded status/waveform checks

After unloaded PWM pass, sources off before reconnecting verified J5 harness.
Secure motor, wheel raised/free, no loose wiring or forced shaft/stall. First attempt
planned12V/0.25A input limit, one400ms20% burst. Do not silently raise current/duty
if it does not start; report current/CV-CC, count delta, fault and rail behavior.
This is a proposed next batch, not a completed motor test. Bulk capacitance can
supply transient current beyond input limit; no thermal/stall qualification is claimed.

## Validation and sources

Warning-free ARM GCC build. `check_image.py` verifies HEX/BIN identity/vectors and
executes compiled ARM instructions with simple MMIO models: startup, timing edges
including uptime wrap, PWM register setup, no repeat/reverse, nFAULT/duty-corruption/
exception shutdown, encoder reads, watchdog setup/no refresh during drive/init failure.
It does not simulate real timers, watchdog oscillator/reset, driver or electrical behavior.
No firmware has been flashed by the agent. User reports individual PWM pulses and full burst observed; numeric waveform and final status not provided. Motor motion and physical watchdog reset remain pending.

Primary references: [ST datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf),
[ST CMSIS device header](https://github.com/STMicroelectronics/cmsis-device-g0/blob/master/Include/stm32g071xx.h),
[ST watchdog driver reference](https://github.com/STMicroelectronics/stm32g0xx-hal-driver/blob/master/Src/stm32g0xx_hal_iwdg.c),
[TI DRV8876 datasheet](https://www.ti.com/lit/ds/symlink/drv8876.pdf).

## First motor attempt, user report 7 November 2026

Motor twitched, input supply entered CC, CubeProgrammer lost connection to device0x460.
No rail minimum/final RAM/current waveform provided. Startup supply sag possible, not established.
Stop motor retries/current increases pending unloaded MCU/rail recovery check.

## Later motor attempt, user report 7 November 2026

After explicitly setting0.25A limit, user reports brief free rotation, no STM32 shutdown/disconnect,
and no falling3.0V TP6 scope trigger. Earlier actual current setting remains uncertain.
Final RAM/encoder delta and actual current/CV-CC remain pending. No further command needed to read them.

## Powered burst PASS, screenshot 7 November 2026

Connected,target3.30V. Status magic4D4F504D,fault0,outputs_ok1,state4,elapsed0x195=405ms,
nFAULT1,wake_count1,duty0,watchdog_started1. Encoder0x33B=827 versus start0.
User observed brief raised motor rotation; no lost connection on this attempt at explicit0.25A limit.
Current/CV-CC not supplied. No calibrated speed/load/thermal or independent watchdog reset qualification.
No further left-motor command required for this milestone; power down before disconnecting harness.

Follow-up user confirmation: successful burst stayed in CV with no CC at0.25A limit. Actual current magnitude not supplied.
