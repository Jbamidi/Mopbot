# Bumper and ToF firmware

## Wiring from the checked-in KiCad netlist

- Left/right bumpers: PC2 / PC3, active low. Switches close to ground. Firmware enables internal pull-ups in addition to the planned PCB pull-ups.
- ToF: three VL53L0CXV0DH1 devices (VL53L0X API), left / center / right.
- I2C2: PB10 SCL and PB11 SDA, AF6, external pull-ups required.
- XSHUT: PC9 / PC10 / PC11, open-drain outputs. Sensor board pull-ups must be present.
- GPIO1 interrupt connections are PB0 / PB1 / PB5. The current driver polls measurement readiness over I2C, so it does not configure these as interrupt inputs.
- Runtime 7-bit addresses: 0x30 / 0x31 / 0x32. ST's API uses shifted addresses 0x60 / 0x62 / 0x64.

## Behavior

Boot keeps motor outputs stopped. It holds all sensors in shutdown and releases one at a time, checks model identity, runs ST initialization/reference calibration, and changes its address before releasing the next sensor. Failures leave the affected sensor in shutdown. Ranging is sequential single-shot with a 33 ms measurement budget and a 20 ms foreground scheduler interval; initialization is blocking and only permitted while disarmed.

A bumper press stops outputs on the first foreground observation. Release must remain observed high for 20 ms. Press/release is not an interrupt-based or independent hardware emergency stop. A broken normally-open bumper wire cannot be distinguished from an unpressed switch.

Board D blocks at 450 mm and clears at 1000 mm. The Nucleo hardware profile blocks at 200 mm. For the Board D rules on no-target results, recovery and the 500 ms freshness limit, see [PCB bring-up](pcb-bringup.md#board-d-update-december-1-2026). The Nucleo hardware profile clears at 250 mm and rejects invalid results or data older than 250 ms. Both profiles require all three sensors for motor bench commands.

These thresholds are provisional. They are not a validated stopping-distance guarantee. Check mounting, field of view, cover-glass effects, reflectivity, speed and coast-down before floor operation. Cliff/drop detection is not implemented by these sensors.

New robot fault bits: bumper 0x20, obstacle 0x40, sensor unavailable/stale 0x80. Faults clear wheel and cleaning requests and remain latched. Recovering sensor data does not restart motors.

## UART commands

- H: report bumper states, left/center/right distances in mm, ST range status, validity, age, and current sensor fault mask.
- I: retry initialization while disarmed. It does not clear a robot fault or arm motors. Wait for all three fresh samples afterward.
- X: explicitly clear the latched fault only when driver, software feedback, and all proximity sources are clear.
- A: arm after all checks pass. A missing ToF sensor blocks arming and latches a sensor fault.
- S: immediate software stop.

With no ToF hardware attached, existing motor commands are now intentionally blocked. Do not bypass the interlock for floor operation.

## Build and validation

ST driver version/source commit and license are recorded in Drivers/VL53L0X/PROVENANCE.md. Vendor comments and licensing are retained; project-owned new C code has no comments.

Host mocks exercise debounce, hysteresis, fresh-data gating, fault latching/clearing, address sequencing, reference-calibration calls, sequential ranging, transport failure and recovery. These do not validate actual I2C waveforms, sensor accuracy, electrical timing or stopping distance. The I2C adapter uses conservative standard-mode timing for the current 16 MHz APB clock; verify bus timing and pull-up/rise-time behavior on hardware. It has 10 ms transaction timeouts and peripheral abort/reset, but does not implement nine-clock stuck-bus recovery.

The .ioc is not updated by these handwritten drivers; sensor initialization is called from a preserved USER CODE block. Keep the manually maintained CMake source list and sensor files when regenerating CubeMX code.
