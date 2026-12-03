# Mopbot PCB bring-up

## Board D update (December 1, 2026)

The custom PCB build now uses the Board D bench configuration. The older procedures below describe the original firmware where they differ from this section.

- Use `A` to arm after `F` shows clear readiness. Send a bounded open-loop command such as `:P 5 0 500` followed by a newline. Board D ramps over 200 ms, caps each wheel at 25% and ends a motion request within 1000 ms. The UART link has no hardware disconnect indication. If traffic stops, the current request expires and the outputs turn off. `S`, J17, either bumper, faults and invalid safety feedback can stop it sooner. Driver faults are checked after the 5 ms wake interval.
- `T` displays raw counts and advisory signed deltas. J5 is forward with PH low, and its encoder sign defaults to -1. J6 is forward with PH high. Encoder-based RPM commands, odometry, and the UART pump test are disabled on Board D. Use the standalone refill image for a pump-only test.
- `N` reports the BMI270 and marks the magnetometer disabled. The firmware does not access the MMC5983MA. `W` marks pump current invalid and reports wheel current using the Board D estimate of ADC mV divided by 1.5. VIN uses the ×11 divider. Use `:E min max left_limit right_limit 0 vdda` to set limits and a measured ADC reference while disarmed. These settings are temporary and cutoff thresholds need meter calibration before battery operation.
- ToF addresses are left/center/right `0x2A/0x2B/0x2C`. The firmware releases each open-drain XSHUT separately, verifies the chip ID and starts continuous ranging. `H` shows the `NO_TARGET` flags. The documented no-target patterns count as fresh and clear. A usable range needs a valid status and a return of at least 0.25 MCPS. Ranges at or below 450 mm block motion. A usable range at or beyond 1000 mm clears that sensor. Transport errors or samples older than 500 ms cause a sensor fault. Recovery retries while disarmed at two-second intervals, and a latched fault still needs `X` or J17 before rearming.
- Board D uses the existing external pull-ups on J15, J16 and J17, with immediate assertion and 20 ms release filtering. The cliff sensors were removed from the assembled robot on December 2. Board D skips their ADC readings and calibration and reports `CLIFF=DISABLED`. Keep the bumpers in the loop. A dark or covered ToF sensor can report no target, and the forward ToF sensors do not detect drop-offs. Use a current-limited bench supply with both wheels raised for the initial integrated checks. The handoff does not establish floor or battery performance.

### Cleaning demo

On a level floor away from drop-offs, prime the pump, point Mopbot into a clear area, and keep the power switch accessible. Press and release J17 to start. Press it again to stop both wheels and the pump. UART `S` also stops the run. If a fault latched, resolve its cause. The first J17 press-and-release clears a resolved fault, and a separate press-and-release starts a run.

The demo drives forward at 20% PWM. When a ToF reports an obstacle, the bot stops forward motion and pivots in place at 16% PWM until all three sensors stay clear for 150 ms. It turns away from a blocked side when the other side is clear. If both sides are blocked, it turns away from the nearer valid return when the distances differ by more than 50 mm, and uses its default turn direction when the readings give no clear preference. If a front bumper hits, the bot stops, backs up for 3.5 seconds at 16% PWM, then pivots away from the contact before resuming. Keep the area behind the bot clear for backup. A bumper still pressed at the end of the backup stops the run and latches a fault.

The pump runs at 50% PWM only while fresh encoder measurements show both wheels moving forward. It turns off during backup, pivots, stops, or loss of forward feedback. The demo has no automatic run or clear-path timeout. J17, UART `S`, stale ToF data, and encoder, driver or power faults can still end a run.

`F` shows `DEMO=1` while the run is active, including when it is waiting to turn. `H` reports which sensors are marked blocked in left, center, right order. Check flow and verify that J17 stops both wheels and the pump during the integrated run.

Prepared 2026-11-03. This is a restrained bench-test build. For the November 11 hardware results and the next tests, see [firmware-test-status.md](firmware-test-status.md#resume-here-custom-pcb-bench-tests).

## Before powering the new PCB

1. Inspect solder joints, polarity and bridges; check resistance for obvious power-to-ground shorts with power disconnected.
2. Leave motors and pump disconnected during initial power and programming checks. Use a current-limited DC bench supply for first power-up if available, with a limit chosen for your board/load. Do not rely on software current measurements for short-circuit protection.
3. Verify the regulated 3.3 V rail and the switched IMU supply with a meter before connecting debug or UART equipment. Stop for abnormal heating/current.
4. Confirm your actual board matches the repository schematics. The firmware does not protect against reversed wiring, incorrect footprints, or assembly errors.
5. Initial liquid tests come last, in a spill-safe setup with protected electronics. Do not dry-run a pump unless its manufacturer permits it.

## Debug/programming connections

J3: pin 1 target 3.3 V reference, pin 2 PA13/SWDIO, pin 3 ground, pin 4 PA14/SWCLK, pin 5 NRST. Verify connector orientation on the physical PCB. A debugger voltage-reference connection is not automatically a target power supply.

J4: pin 1 ground, pin 2 MCU TX/PD5 (connect adapter RX), pin 3 MCU RX/PD6 (connect adapter TX). Use 3.3 V logic UART, 115200 baud, 8 data bits, no parity, 1 stop bit, no hardware flow control. Do not connect RS-232-level signals. The Nucleo default PA2/PA3 serial path is not used; those pins are cliff analog inputs.

## Build and images

Existing local debug build: firmware/mopbot/build/LocalDebug/.

From the repository root, with arm-none-eabi tools on PATH:

```sh
cmake --build firmware/mopbot/build/LocalDebug
```

For a fresh build, from firmware/mopbot with the compiler tools on PATH:

```sh
cmake --preset Debug
cmake --build --preset Debug
```

The build produces mopbot.elf (symbols for debugging), mopbot.hex and mopbot.bin. Load ELF or HEX through STM32CubeProgrammer/ST-Link; these carry address information. A raw BIN requires flash base 0x08000000. Verify programming, then reset. No flashing is performed automatically.

The current user-local compiler is bundled under STM32CubeIDE's GNU-tools plugin. That absolute installation path is not a portable project dependency.

Startup reports "Mopbot PCB bring-up". Actuators are disarmed. If a watchdog reset was detected, a fault is latched. Do not change option bytes or disable the watchdog to work around faults without understanding the cause.

## Diagnostic-first sequence

Send individual commands and wait for each reply. Do not paste the entire checklist into the terminal: the queues are finite and runtime initialization can be lengthy.

| Command | Meaning / expected result |
|---|---|
| ? | Brief command help |
| Q | Robot mode and latched faults |
| F | Separate DRIVER, PROX, CLIFF, POWER and BUTTON readiness blockers |
| W | Battery/current estimates, raw ADC readings, voltage reference assumption and limits |
| N | BMI270 and MMC5983MA IDs, raw axes, validity, errors and ages |
| H | Bumper states, all three ToF distances/statuses/ages |
| J | Cliff off/on/contrast/baseline/calibration/drop state |
| T | Raw encoder counters and combined driver fault |
| V | Encoder RPM/count deltas/intervals/status |
| O | Live wheel-odometry configuration, validity and pose |

Driver=0, PROX=0, CLIFF=0, POWER=0 and BUTTON=0 are required for arming, together with no latched fault. There is no sensor-bypass or automatic-arm mode. Disconnected/uninitialized components will block motion; diagnose them rather than force movement.

## Power monitoring: validate before attaching actuators

Battery divider from the schematic is 100k over 10k (11:1), sampled on PB12/ADC16. Left current is PA5/ADC5, right PC4/ADC17, pump PC5/ADC18. ADC1 is shared with cliff sensing and is initialized idempotently rather than reset on every client initialization.

W reports current estimates using DRV8876 nominal IPROPI scaling 1500:1 and schematic load resistors 10k, 10k, 2.2k. These are sampled estimates affected by PWM phase, offsets and tolerances, not precision continuous peak-current measurement. Compare raw/current outputs with instruments.

Default software test limits are battery 10500..12900 mV, left/right 400 mA, pump 1500 mA, with assumed analog reference 3300 mV. These are provisional settings for the reported 3S source, not a battery-manufacturer/BMS protection specification. Confirm exact battery chemistry, permitted cell voltage, current capability and protection requirements. Keep independent battery protection in place.

Measure VDDA/reference with a meter and compare W battery voltage with the actual supply. Adjust while disarmed:

```text
:E 10500 12900 400 400 1500 3300
```

Parameters: minimum battery mV, maximum battery mV, left mA limit, right mA limit, pump mA limit, measured analog reference mV. Newline terminates every colon command. Limits take effect only after a fresh power sample; changing them never clears a fault or arms. The firmware limits allowable entries and rejects inverted ranges. Settings are RAM-only and revert after reset.

Sampling is approximately every 50 ms. Invalid/saturated or >150 ms-old power feedback blocks arming; a violation during an armed session stops outputs and latches POWER. This is software supervision, not a substitute for fuses, the battery BMS, driver current regulation or a hardware emergency stop.

## Inertial checks

BMI270: I2C1 PB8/PB9 AF6, address 0x68 (SDO grounded), expected chip ID 0x24. MMC5983MA: address 0x30, expected product ID 0x30. PC12 controls their shared switched supply. PC6/PC7 interrupt pins are configured as inputs but measurements are polled.

N reports raw signed sensor axes. BMI270 is configured for 100 Hz, +/-2g and +/-250 deg/s; readout is approximately every 20 ms, not FIFO streaming. At rest one acceleration axis should show approximately 1g (about 16384 counts for the configured range, subject to board orientation); gyro should be near its stationary bias. Nominal gyro scale is 32768/250 counts per deg/s. Magnetometer values are centered 18-bit counts, nominally 16384 counts/gauss.

Y retries/power-cycles inertial setup only while disarmed. Failure stays visible in N; raw inertial diagnostics are not currently an arming gate because no live motion controller relies on them. No gyro bias calibration, mounting transform, compass hard/soft-iron calibration, tilt-compensated heading or sensor fusion is claimed. Do not use raw magnetic axes as a validated robot heading. Nearby motors and wiring can disturb readings.

Source references: [Bosch official SensorAPI](https://github.com/boschsensortec/BMI270_SensorAPI), [MEMSIC datasheet](https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MMC5983MADatasheetRevA.pdf), [STM32 pin definitions](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf).

## ToF, bumpers and cliffs

H should show all three ToF sensors valid with status 0 and fresh ages. Clear obstacles by at least the recovery threshold (1000 mm on Board D or 250 mm on the Nucleo hardware profile) before clearing faults. I retries ToF setup only while disarmed. ToF sensors are ranged sequentially to reduce interference; the scheduling poll interval is 10 ms. I2C waits are bounded but not completely asynchronous.

Press each bumper: its state must assert immediately. Release must remain stable for 20 ms. Disconnecting a switch cable is not necessarily distinguishable from an unpressed switch with this circuit.

For cliffs, place the entire robot on a verified supported reference floor with sensors at final mounting height. Send K while disarmed; wait for calibration, then J. Require CAL=1, BUSY=0, VALID=1, DROP=0,0 and fresh age. K acceptance means started, not succeeded. Do not calibrate over an edge or on an elevated empty fixture.

Initial tests of artificial drops must physically restrain/support the robot. TCRT5000 mounting, dark floors, sunlight, wet surfaces, thresholds and response time require validation. All three ToF sensors and calibrated cliffs remain mandatory even for wheel tests. See proximity-firmware.md and cliff-firmware.md.

## Encoder and motor tests

1. With outputs disarmed, turn each wheel by hand. T must change only for the intended wheel. Verify approximately 8384 counts for a full gearbox-output/wheel revolution and sensible V readings. Check actual counts rather than assuming the gear ratio/encoder interpretation is exact.
2. Verify forward-sign convention. Configure signs while disarmed, for example ":D 1 -1". Each sign must be +1 or -1. This resets measurement history and pose reference; wait for two samples. This changes reported direction, not motor electrical polarity. Signs revert to board defaults on reset.
3. Verify shared ACTUATORS_ENABLE/PC8 is low at startup/reset/stop, and PA8/PA9/PA10 are not commanding outputs before arming. Check driver fault pull-ups and MCU input levels.
4. Mount the robot so the wheels cannot propel it, while maintaining valid supported-floor cliff readings. Protect against wheel entanglement. Keep a hardware power-disconnect accessible.
5. Send F and Q. If a fault is latched, resolve its source and send X. X returns to idle, never arms. Then A; wait at least 5 ms before a run command.
6. Begin with ":P 5 0 200": left +5%, right zero, 200 ms maximum requested duration. Repeat a separate armed session with ":P 0 5 200" for right. Failure to move at low duty is not an instruction to jump to full power. Check current and wiring.
7. Confirm polarity/sign while restrained, using bounded positive and negative pulses as appropriate. Forward on this PCB selects PH low for left/J5 and PH high for right/J6. Confirm each encoder reports positive RPM during forward motion. Stop and disarm before reversing.
8. Only after open-loop behavior is correct, test C (left +10 RPM), D (right +10 RPM), and P (both +10 RPM), each up to 1000 ms. Colon commands ":L 15", ":R 20", ":B 10 -10" accept bounded speed requests; both-zero B is rejected.
9. Record requested/measured RPM, count interval, current and physical motion. PI defaults kp=1, ki=0.5 are untuned. ":C 1000 500" sets kp=1.000 and ki=0.500 for both test types while disarmed. Allowed kp>0..10, ki=0..10. No gain change extends the test deadline.

All wheel commands remain capped at +/-30% and +/-30 RPM where applicable; requested test duration is <=1000 ms, armed-idle lifetime <=10 seconds. Deadline checks are software-polled, so requested duration is not a measured hard real-time upper bound. A stalled main loop relies on watchdog reset; measure actual worst-case stop latency on hardware.

":P Lpercent Rpercent duration_ms" is an open-loop paired pulse. The legacy L/l and R/r commands still request +/-30% for 500 ms, so do not use those as the first powered test.

## Stop and fault tests before floor driving

S is recognized by the RX interrupt and passed as an urgent request to the main loop, bypassing queued commands. Main-loop servicing then stops/disarms and flushes buffered commands; S is not an independent hardware emergency stop and can be delayed by an in-progress synchronous sensor call.

The PD9 START_PAUSE input is currently **stop-only**: a press stops/disarms, a stable 20 ms release permits later explicit arming. It never starts or resumes movement. BUTTON=1 blocks A.

Both logical button transitions and newly latched fault conditions discard queued commands and any partial command frame. Enter fresh commands after release/recovery; previously buffered movement requests are not retained for automatic execution.

Verify S, PD9, both bumpers, each artificial cliff, close ToF obstacle, each driver fault, stale/invalid feedback and power-limit violations all result in the documented stop/latched-fault behavior. For deliberate watchdog testing, use a restrained, dry setup with no powered actuators and understand the debugger's halt/freeze settings; the assistant has not run this hardware test.

UART errors/overflow stop motion and latch UART. Send a newline to terminate the discarded frame, then resolve conditions and X. RX has 127 usable slots. TX has 255; logs can be dropped under load. After any reset or fault, no motion is automatically restored.

UART reception is now interrupt-driven at priority 1; SysTick remains priority 3. TX queue copying occurs outside the short interrupt-masked publication sections and has a single main-context producer. Do not call debug_uart_write from interrupt handlers without redesigning that ownership rule.

## Geometry, pose and body-velocity tests

User wheel: [Pololu #1430](https://www.pololu.com/product/1430), nominal diameter 80 mm, radius 40 mm. Hubs: [Pololu #1083](https://www.pololu.com/product/1083), 6 mm shaft adapters.

Track width = distance between the centerlines of the left and right tire contact patches, across the assembled robot. Do not use the tire-to-tire inner gap or infer track from hub dimensions.

Once measured, configure ":G 80 TRACK_MM" (replace TRACK_MM with an integer measurement). Geometry defaults to unconfigured: no guessed track width is used. O reports pose; Z resets pose while disarmed. Encoder updates feed live odometry; invalid, skipped, duplicate and stale samples are handled explicitly. Pose invalidation requires an explicit reset/reconfiguration to recover.

":M 30 0" requests a bounded straight body-velocity test at 30 mm/s. ":M 0 300" requests 300 mrad/s rotation. These require configured geometry and use the same guarded paired speed-test path, <=1000 ms, no automatic rearm. Limits are +/-100 mm/s and +/-1000 mrad/s before wheel-RPM scaling. Geometry is nominal and must be calibrated against measured travel/rotation under load.

## Pump testing comes last

U requests <=500 ms at 30% only while a paired closed-loop test is active, both wheels have finite fresh forward feedback >=2 RPM, forward targets and nonzero forward wheel PWM. u stops only the pump; S/fault/stop affects all actuators. The pulse cannot be extended by another U and ends early if the wheel test stops.

Verify PA10 PWM with the pump disconnected first. Confirm correct pump voltage, flow direction, current limit and permitted dry-run behavior from the pump specification before a liquid test. 30% is a provisional test cap, not a guaranteed starting duty or flow rate. See pump-firmware.md.

## What is not finished by a successful build

Board D supports the reactive cleaning demo described above and manual bring-up commands. A demo run does not track coverage. Tank level and water flow require operator checks.

Waypoint-navigation and differential-drive modules are present and host-tested. Waypoint navigation is separate from the reactive cleaning demo. Hardware validation, measured track width, and controller and sensor tuning are required before integrating waypoint navigation into cleaning.

Most firmware sources remain untracked in this working tree; nothing has been committed or pushed by this task. Preserve the intentionally deleted old firmware README.

## Related notes

- firmware-test-status.md: exact checks performed and their limits.
- walkthrough-progress.md: teaching bookmark (resume at Encoders 6).
- proximity-firmware.md, cliff-firmware.md, watchdog-firmware.md, pump-firmware.md: subsystem notes; this runbook describes newer UART RX/power/stop-button additions.
