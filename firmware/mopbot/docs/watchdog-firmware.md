# Watchdog behavior

The independent watchdog (IWDG) is started after boot-time sensor initialization, while motors are stopped. Normal feeding occurs once at the end of a completed main-loop iteration. SysTick and UART interrupts do not feed it.

Configuration: prescaler field 3 (divide by 32), reload 499, window 4095 (window restriction disabled). At nominal 32 kHz LSI this is 32 × 500 / 32000 = 0.5 seconds. The independent oscillator's tolerance affects the real timeout; measure it on the target rather than treating 500 ms as an exact deadline.

ST documentation:
https://www.st.com/resource/en/product_training/STM32G0-WDG_TIMERS-Independent-Watchdog-IWDG.pdf

## Sensor initialization exception

The I command and boot-time ToF setup enter an explicit maintenance scope only while disarmed. Completed I2C attempts and short calibration delays can feed the watchdog inside that scope, preventing intentional long calibration from causing false resets. The scope is closed on success and failure. Outside that scope, these helper calls do not feed it. If motors somehow become armed during maintenance, maintenance servicing refuses to feed.

A loop blocked inside a delay or I2C wait cannot continuously refresh the watchdog: service calls occur before those waits, not inside them. Maintenance is not a general exemption for motion operation.

## Recovery

Early boot captures RCC's IWDG reset flag and clears RCC reset-cause flags. A detected watchdog reset enters the latched WATCHDOG robot fault (0x100), with zero wheel/cleaning requests and stopped motor outputs. UART prints WATCHDOG RESET; FAULT LATCHED; X REQUIRED. X requires all existing software/driver/proximity clearance checks and returns to Idle without arming. A and a new motion command remain separate explicit actions. No old command is restored.

Once started, IWDG cannot be stopped in software; resetting is the recovery mechanism. Error_Handler does not feed it.

## Hardware validation still required

Use software-start watchdog option-byte settings (IWDG_SW enabled). This firmware does not change option bytes or support an automatically started hardware watchdog during the earlier boot initialization.

Verify that external nSLEEP pull-downs hold all motor drivers disabled during MCU reset and GPIO high-impedance intervals. A watchdog reset is not an independent hardware emergency-stop circuit.

Initially disconnect motor power and deliberately halt/stall execution after watchdog startup to verify the reset cause, nominal timeout, and PC8/nSLEEP behavior. Debugger watchdog-freeze settings may prevent the reset while halted; the firmware does not enable debug freezing. A physical reset/timing test has not been performed.

Host mocked-register tests cover configuration, clock/status timeout paths, clock-counter wrap, refresh gating, maintenance restrictions, and fault latching/clearance. They do not emulate the real watchdog oscillator or prove electrical motor shutdown.
