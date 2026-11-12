# Firmware verification status

Custom PCB bench status as of 2026-11-11. The original software checks and historical build hashes are retained below. Separate Nucleo checks are in [nucleo-testing.md](nucleo-testing.md).

## Resume here: custom PCB bench tests

The PCB was programmed through the standalone ST-LINK/V2, the flash write was verified, and the MCU reset successfully. SWD reads showed an advancing firmware uptime counter; target reference was about 3.3 V. The USB-to-UART adapter on J4 received the heartbeat and sent diagnostic commands successfully.

| Subsystem | What passed or was observed | Still open |
|---|---|---|
| Battery sensing (R2, R3, TP4, PB12) | TP4 measured 6 V with a 12 V input and the ADC saturated at 4095. With R2 removed and R3 left in place, TP4 measured near 0 V; after power-up the ADC reported raw 4 and a power fault. UART and SWD still worked. | Install the specified 100 kΩ, 1%, 0805 R2, verify R3 is 10 kΩ, then verify TP4 is about 1.1 V at 12 V. Compare UART `W` with the meter and verify the ADC still reads correctly after the overvoltage. Battery supervision and motor arming remain blocked with R2 removed. |
| ToF (J8 left, J9 center, J12 right) | All three ports passed individually; all three also returned fresh, valid distances together. A close object asserted the obstacle flag (`0x40`). | Verify the obstacle flag clears when all channels see at least 250 mm, then test real placement and targets. Deferred until the sensors are mounted; loose wires were in view on the bench. |
| Bumpers (J15 and J16) | Both inputs read 0 released, 1 held, and 0 after release. The bumper fault bit asserted during the press. | Verify installed switch/cable reliability and actual motor stopping once actuator testing is possible. |
| Start/pause (J17 / PD9) | Released state read `BUTTON=0`. The held switch also read 0, including after reseating; a direct SWD input read stayed high during the first attempt. | With bench supply and USB power disconnected, test continuity across J17's solder pins with the switch plugged in: open released, closed held. Trace the harness or PCB path as indicated. Then verify the firmware input and stop/disarm behavior. Deferred at user's request. |
| BMI270 accelerometer and gyroscope | ID `0x24`, valid fresh samples and zero reported errors; tilting the PCB shifted acceleration from Z toward X as expected. | Verify axis orientation in the assembled robot, gyro response against a known rotation, bias, and calibration. |
| MMC5983MA magnetometer (U3) | TP19 measured 3.3 V on the shared IMU rail; the reported U3 dot orientation and `5983` marking agree with the design. Existing firmware reported `MAG ID=0x0 ON=0 VALID=0`, including after retry. | The enhanced `N` diagnostic was built but **not flashed**. When resuming, flash the verified custom PCB build and check `ID_STAGE` and `I2C_ISR` to distinguish an address NACK, a later transfer error, or a valid ID response. Shared rail voltage does not prove power or signal continuity at U3 itself. Verify magnetic response and calibration if communication is restored. |
| Cliff sensors (J13 left, J14 right) | Bench module is a Pololu QTRX-HD-01 consistent with the analog variant; its back labels are V/G/C/S. Both PCB inputs responded to white paper in separate tests: J13 rose from 2–3 to 672–712 counts; J14 rose from 0–14 to 159–187 counts. | Deferred until a second module is available. Verify both channels together at their intended height, and verify contrast on the actual floor before calibration. J14 bench contrast was below the current 200-count calibration minimum. Mounted calibration, artificial-drop detection/recovery, and stop behavior remain unverified. |
| Encoders and drive | Both encoder inputs and directions were exercised on the Nucleo. The custom PCB reported idle counters; no wheel motion was tested on it. | **Next bench test:** verify both encoder inputs on this PCB with the motor leads disconnected from the PCB drivers. Then verify counts per actual wheel revolution and forward sign; test motor driver outputs, direction, PWM, fault pins, current feedback, open/closed loop control, and stop latency with the robot restrained. |
| Pump and other power readings | No powered pump test. One `W` sample after R2 removal showed pump raw ADC 1014 (~557 mA reported); actual load current was not confirmed. | Recheck the pump current sense with the pump confirmed disconnected, then validate current scaling and limits, output/stop behavior, and safe flow/volume testing. |
| Safety and full robot behavior | Bench sensor tests were done disarmed. | Verify custom PCB watchdog/reset recovery and actual stop behavior for each interlock; measure timing, track width, and real odometry. Autonomous cleaning integration and validation remain open. |

Until the battery divider is restored and the required safety inputs are verified, keep powered bench tests diagnostic only, with motors and pump disconnected.

## Passed checks

- STM32G071 Cortex-M0+ Debug cross-build with the locally installed STM32CubeIDE GNU toolchain.
- ELF, Intel HEX and raw BIN generation.
- Final Debug link: 99192 bytes flash (75.68% of 128 KiB), 4896 bytes statically reserved RAM (13.28% of 36 KiB); this is not a runtime stack high-water measurement.
- Host tests compiled with -Wall -Wextra -Werror and AddressSanitizer/UndefinedBehaviorSanitizer:
  - Encoder first sample, 16/32-bit wraparound, reverse sign, timestamp wrap, zero interval and ambiguous half-range delta.
  - Power scaling, default limits, over/undervoltage, estimated overcurrent, ADC saturation, stale samples, configuration rejection and timestamp wrap.
  - Strict numeric configuration parser and existing paired-speed parser; 100000 randomized malformed-input cases.
  - ToF hysteresis/freshness, bumper release filtering, cliff calibration/detection/recovery/freshness.
  - PI bounded output/anti-windup/overspeed/nonfinite input, paired-control duplicate-feedback rejection and pump freshness/retrigger restrictions.
  - 125 ideal-wheel odometry/navigation simulations over goals/headings, meeting the test's 11 mm final-position bound. These bypass physical motor dynamics and are not evidence that the real robot tracks waypoints.
  - Actual UART queue implementation with mocked registers: TX order/wrap/full rejection, saved interrupt-state restoration, ISR draining while enqueueing, RX order/wrap/overflow/error recovery, and urgent S queue flushing.
  - Robot-control integration with mocked hardware: power arming block, armed-session fault stops, stop-only button and pump interaction, explicit fault recovery, watchdog-reset latch.
  - Actual wheel-odometry adapter with mock board constants: configuration validation, count integration, duplicate suppression, missed-sample invalidation, reset, freshness and armed configuration rejection.
  - Actual inertial adapter with mocked I2C/Bosch API: IDs/configuration, raw axes, 18-bit magnetometer decode, stale data, offline/retry behavior and armed initialization rejection.
  - Actual motor_test command dispatcher linked with real control/parser/session modules and mocked hardware: configuration/body-motion/PWM commands, urgent S, button press/release and new-fault queue flushing, malformed frames, receive errors and diagnostic dispatch.

## Historical Debug image SHA-256 (2026-11-08)

Build directory: firmware/mopbot/build/LocalDebug. These hashes identify the November 8 artifacts, not the later PCB diagnostic build or a source-tree commit.

- mopbot.elf: b456737afc9d7cfb6c03e186111f9fe1c148c74d3abf4b25125bd79992c15a40
- mopbot.hex: cbfd6b4e3846c0047e51bdec3284c4614d666409b8cc26e8c382d6fb6aaac261
- mopbot.bin: c4eaa68f1efed88e71a8d5febe268a98e71ac7ec12a64316f74f8c5e98946e5c

Rebuilt 2026-11-08 after adding a separate Nucleo target. The custom-PCB BIN/HEX are unchanged; ELF debug information changed with source line mappings.

Temporary test sources/adapters/binaries are removed after execution, following the user's existing request. Firmware and this result summary remain. A persistent automated test suite would be beneficial later but is not silently retained against that preference.

## Remaining verification scope

- Hardware peripheral timing, ADC settling/reference accuracy, UART electrical levels, I2C rise times/clock stretching/recovery, interrupt latency or real-time stop bounds.
- Actual battery chemistry/BMS limits and driver/pump current-limit component behavior.
- Encoder count scale and sign on assembled wheels, motor electrical polarity, PI gains or mechanical stopping distance.
- ToF optical performance, cliff mounting/floor/ambient-light behavior, cable-failure coverage.
- BMI270 axis mapping and calibration in the assembled robot, and magnetometer communication/calibration/interference.
- Physical pump flow, current, dry-run permission or volume calibration.
- Debugger/watchdog interaction and reset pin behavior.
- Complete autonomous cleaning integration.

Use pcb-bringup.md and record observations before enabling longer/unrestrained operation.
