# Right ToF image � J12

**Corrected image revision:** The first images mistakenly used unconnected PB6/PB7. These images now use the actual board nets PB10/SCL (U2-30) and PB11/SDA (U2-31). Rebuilt all three with board-contract and compiled transport checks PASS. Reload the HEX from disk and reflash; magic/commands/RAM map are unchanged. No wiring change is required for this firmware correction.

Flash `build/mopbot_tof_right.hex` for **J12 only**. Build with `./build.ps1`.

Three separate STM32G071RBT6 main-board programs, for the already confirmed Adafruit 3317 VL53L0X modules. Existing MCU/motor/pump/IMU/magnetometer programs are preserved. No CAD changes or flashing performed by the assistant.

## Images

| Position | Main connector | Folder under firmware | Flash file under that folder | Magic at 0x20000000 |
|---|---|---|---|---|
| Left | J8 | tof_left_bringup | build/mopbot_tof_left.hex | 4D4F5054 |
| Center | J9 | tof_center_bringup | build/mopbot_tof_center.hex | 4D4F5056 |
| Right | J12 | tof_right_bringup | build/mopbot_tof_right.hex | 4D4F5057 |

Each folder contains its own source, build script, linker script, checker, compatibility adapter, pinned vendor sources and license. Each image releases only its named XSHUT line; the other two remain open-drain low. It uses default 7-bit address 0x29 and does not reassign addresses. Connect only ONE sensor. To test another module on the same J8 connector, reuse the left image; to test each main-board connector, move the module with power off and use the matching image.

## Jumper wiring — power off first

Disconnect supply, ST-LINK and all loads before connecting or changing wires. Leave J5/J6/J7 and all other remote sensors unplugged. Use short approximately 10–20cm jumpers, secure female sockets on both male headers, and prevent exposed adjacent metal from touching. Use six separate wires; verify actual square PCB pad 1/net rather than a left-to-right picture. Mark the sensor VIN end because its header is unkeyed.

| J8 / J9 / J12 pin | Sensor label |
|---|---|
| 1 | VIN |
| 2 | GND |
| 3 | SDA |
| 4 | SCL |
| 5 | SHDN / XSHUT |
| 6 | GPIO |

These are signal connections, not straight-through physical pin order. Do not use the motor harness pin order. Supply sensor VIN from the main logic rail; do not attach another 3.3V/5V source or use the sensor's regulated 2.8V output as VIN. GPIO is observed as an input but the test polls I2C readiness rather than servicing hardware interrupts.

Before power, check each end-to-end connection and adjacent-wire isolation with the meter. Confirm VIN-to-GND is not a new stable near-short and orientation is correct. Sensor XSHUT is open-drain low/released, never driven high by this program. VIN remains powered while sensor is in shutdown: command 3 is NOT physical power isolation.

## First test — left/J8

1. Begin with J8 connected to one sensor and all actuator/other sensor harnesses unplugged. Bench output OFF, retain the established normal protected J1 input at 12V/50mA limit. No external logic-rail injection. Inspect the wiring before enabling power; stop if sustained CC, rail collapse, unusual heat or smell. Do not raise the current limit blindly.
2. Connect the known-good ST-LINK by function with VTref sense and common ground; probe supply outputs disconnected. Flash the matching HEX with Verify + Run. Reconnect Hot plug to observe RAM without resetting. Programming mode Normal/software reset follows the existing working setup; no option-byte changes.
3. Read 0x20000000, size 0x80, width 32-bit. Expected baseline: correct magic, fault 0, outputs_ok 1, state 1, xshut_released 0, address 29 hex, position 1/2/3 matching image. The selected sensor VIN should be near TP6 (previously approximately 3.37V); SHDN should be low. This main-rail sensor supply is separate from switched IMU rail TP19, which this image keeps disabled.
4. Write ONE 32-bit value 1 to 0x20000020. Wait for state 2 and xshut_released 1. Selected sensor SHDN should rise to its own module pull-up level, approximately 2.8V; VIN should remain near TP6. Other shutdown lines remain low. No initialization or ranging has started yet. Check the supply remains CV.
5. Write ONE 32-bit value 2 to 0x20000020, without resetting between commands 1 and 2. Eight model-ID reads must equal EE hex. The library then performs initialization/reference calibration, sets a 33ms timing budget and starts continuous ranging. State 6 during initialization, then state 3. Initialization may take several seconds on this intentionally slow GPIO bus. There is no automatic retry.
6. After about 10 seconds, read 0x80 RAM twice, approximately 2 seconds apart. Expect fault 0, outputs_ok 1, model_id EE, good_reads 8, initialized 1, state 3, increasing samples and an even sequence for a completed record. Distance at 0x20000040 is millimetres displayed as hexadecimal by CubeProgrammer: 0000012C=300mm. Sample count is at 0x20000050, not the MMC image's old offset.
7. Point the sensor at a broad matte light-colored card approximately 100–500mm away. Move it nearer/farther and compare distance and status. Keep hands away from exposed live conductors. Remove any shipping optical film if present without touching/scratching the optics. A distance number alone is not a valid-range guarantee; inspect the device status and see limitations below.
8. Write 3 at 0x20000020: state 4, xshut_released 0, all SHDN lines low, bus pins released. Confirm SHDN low. VIN stays near TP6. Physically turn supply OFF and disconnect ST-LINK before moving any jumper or changing sensor. Repeat with the center/J9 or right/J12 image as applicable.

Cold-start/power-cycle for a fresh trial after stop or a latched fault. Command 2 directly from state 1 does nothing. Commands remain visible in RAM after handling, as in previous tests. No motors or pump are commanded by any of these images. CPU halt can leave the ToF ranging; use physical supply OFF as the immediate stop.

## RAM map — hexadecimal offsets from 0x20000000

| Offset | Meaning |
|---|---|
| 00 | Position-specific magic, table above |
| 04 | Approximate polled tick_ms |
| 08 | Fault, 0 normal; decimal codes below |
| 0C | outputs_ok, 1 means expected GPIO register configuration/latches |
| 10 | Model ID, EE hex expected |
| 14 | Good explicit identity reads, 8 expected; library also checks ID |
| 18 | Bus levels: bit0 SCL/PB10, bit1 SDA/PB11; 3 idle high |
| 1C | Stage: 1 identity, 2 library initialization, 4 wait-ready, 5 result read, 6 record complete |
| 20 | Command, write one 32-bit word here |
| 24 | State: 1 shutdown-ready, 2 released-waiting, 3 ranging, 4 shutdown-done, 5 fault-shutdown, 6 initializing |
| 28 | Selected XSHUT release software latch, 0/1; not a measured voltage |
| 2C | 7-bit sensor address, 29 hex |
| 30 | Explicit ID attempts, normally 8 |
| 34 | Last explicit model ID |
| 38 | Revision-ID byte |
| 3C | Position: 1 left, 2 center, 3 right |
| 40 | Distance in millimetres, latest completed record |
| 44 | Raw RESULT_RANGE_STATUS register byte |
| 48 | Device status: (raw byte >> 3) & 15; NOT ST API PAL range status |
| 4C | Last RESULT_INTERRUPT_STATUS byte |
| 50 | Completed sample count |
| 54 | Approximate last sample tick |
| 58 | Sequence: odd updating, even record complete |
| 5C | Total ready polls |
| 60 | Return signal rate, unsigned Q9.7 MCPS; divide by 128 |
| 64 | Ambient rate, unsigned Q9.7 MCPS; divide by 128 |
| 68 | Effective return SPAD count, unsigned Q8.8; divide by 256 |
| 6C | Selected GPIO input level, 0/1; no ISR/interrupt qualification |
| 70 | Last bus register attempted |
| 74 | Library initialization and start completed, 1 |
| 78 | Requested timing budget, 33000 microseconds |
| 7C | Reserved 0 |

Fault codes (decimal): 1 exception; 2 output-register mismatch; 3 bus not idle; 4 SCL release timeout; 5 write-address NACK; 6 register-byte NACK; 7 read-address NACK; 8 wrong model ID; 9 data-byte NACK; 10 initialization/calibration/timing-budget failure (including library timeout); 13 no ready result within 500ms. First bus fault is retained. Errors latch shutdown, release the bus and require a new cold start; no silent retry/rearm. Optical invalid results are retained with device status and do not themselves trigger communication fault shutdown. Never interpret an invalid/stale measurement as clear space.

## Implementation and verification limits

- Uses Pololu's VL53L0X library at commit 9f3773cb48d4e4e844d689cfc529a06f96d1d264, MIT license retained in each vendor folder. Vendor files are unmodified; SOURCE.json records their hashes. Source: https://github.com/pololu/vl53l0x-arduino . The small Arduino/Wire compatibility layer supplies GPIO I2C and a millisecond clock without requiring Arduino or HAL.
- The library performs the established SPAD/tuning/reference-calibration initialization instead of a guessed minimal register sequence. It starts back-to-back continuous ranging; the main loop polls/read-clears coherent 12-byte result blocks approximately every 100ms plus bus overhead. Slow bus and polled clock mean this is not a precisely timed sample-rate test.
- Device status 11 (0B hex, often raw byte 58 hex) indicates the sensor's normal ranging-complete code. It is not ST's standardized PAL status 0. This program does not implement the full ST PAL sigma/DMax validity processing; examine target response, status and signal/ambient data, and do not use these diagnostics as robot navigation firmware. ST core reference: https://github.com/adafruit/Adafruit_VL53L0X/blob/master/src/core/src/vl53l0x_api_core.cpp .
- Motor sleep PC8 and PWM PA8/PA9/PA10 remain low, directions PD0/PD1 low, local sensor gate PC12 low and cliff controls PC0/PC1 low. Other ToF XSHUT lines remain low. SWD remains available. Fault/exception paths assert all shutdowns and actuator-off latches. GPIO register checks do not prove actual output voltages or external load behavior.
- Build.ps1 compiles and links Cortex-M0+ images with warnings treated as errors. The checker validates vectors, HEX/BIN agreement, fixed status address, vendor hashes, real compiled vendor initialization under register-transfer mocks, 20 completed frames, distance/rate/status extraction, selected open-drain shutdown, command sequencing, ID/NACK/init-timeout/range-timeout/error/exception behavior and GPIO transport ACK/NACK/SDA-pin/SCL-timeout cases. Mocks do not establish physical timing, optics, signal integrity or actual sensor function.
- No dedicated interrupt ISR, multi-sensor enumeration, cover-glass calibration, crosstalk/ambient qualification, navigation or reliable stopping implementation is included. Each sensor stays at default 0x29.

## Rebuild

From the desired firmware folder, run `./build.ps1` in PowerShell. It locates the installed CubeIDE ARM GCC/G++ and Python313, builds HEX/BIN/ELF, runs the compiled-image tests and prints SHA256 hashes. Require PASS before flashing any rebuilt image. Previously observed agent compiler-launch limitation did not recur in this continuation: all three initial images built and passed their checks locally. Existing firmware folders were untouched.
