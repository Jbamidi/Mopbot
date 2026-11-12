# Bounded pump firmware

## Hardware mapping

Current main-board schematic: PA10 = PUMP_PWM, TIM1 channel 3 AF2; PD8 = active-low PUMP_nFAULT; PC8 = shared ACTUATORS_ENABLE/nSLEEP for both wheel drivers and the pump driver. U7 PH is tied to 3.3 V and PMODE to ground. Direction is fixed by wiring, not software. Verify actual pump flow direction and current limit before applying power. Driver operating modes: [TI DRV8876 datasheet](https://www.ti.com/lit/ds/symlink/drv8876.pdf).

The pump reuses the existing 20 kHz TIM1 configuration. No second timer initializer changes the wheel frequency. All three compare registers are zeroed on initialization, arming, global stop and fault. Pump-only stop sets CCR3 to zero without lowering the shared enable or stopping wheel PWM. Updates use timer preload plus a software update event.

## Current UART test

This is a bounded bench/test implementation, not automatic water delivery.

- Complete all normal sensor readiness, cliff calibration and explicit fault clearing.
- A arms; P starts the existing two-wheel +10 RPM, 1000 ms test.
- Once both encoders report forward speed, uppercase U requests 30% pump duty for at most 500 ms, clipped by any earlier wheel-test stop.
- Lowercase u immediately cancels pumping without intentionally stopping the wheel test.
- S stops wheels and pump and disarms. Any sensor/driver/control fault does the same.

U is rejected when no paired speed test is active, in idle/fault, while already pumping, with missing/stale encoder feedback, with either target non-forward, or with either actual wheel below 2 RPM. It cannot extend an active pulse. It does not extend the wheel test or armed lifetime.

The portable policy requires cleaning mode, an explicit cleaning request, arming, finite forward targets, valid forward measurements at least 2 RPM and measurement age <=150 ms. The board adapter also checks encoder interval <=150 ms, both statuses OK, and matching intervals. The output layer independently requires an armed, running paired session, both forward direction locks, nonzero wheel PWM, no driver fault, and enabled timer outputs. Loss of eligibility cancels the pulse; it does not pause it for automatic restart.

On successful U, DRIVING transitions to CLEANING while preserving wheel targets. Expiration, loss of forward motion, or u clears the cleaning request and returns to DRIVING if the wheel session remains valid. Other fault/stop paths remain FAULT or IDLE. Each new pulse requires a new explicit U.

## Not yet validated / not implemented

30% PWM is a provisional test cap, not a guaranteed starting duty or flow rate. 2 RPM is only a software gating threshold, not proof the robot is translating (wheels can slip or spin while lifted). There is no pump-current ADC feedback, flow sensor, tank level, dry-run detection, dispense-volume calibration, priming mode, or autonomous cleaning orchestration yet.

Firmware build and host policy/integration tests passed; GPIO waveform, electrical polarity, physical flow and current have not been tested. Use the correctly wired driver and a current-limited DC supply; never power the pump or wheel motors directly from the MCU or a waveform-generator output. Do not run a pump dry unless its manufacturer allows it. Make initial electrical checks with the pump disconnected; perform later liquid tests in a spill-safe setup with protected electronics and restrained robot.

Handwritten configuration is not yet mirrored in CubeMX .ioc. Preserve it during regeneration.
