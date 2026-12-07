# Mopbot: continue remaining main-board assembly

Updated 8 November 2026, America/Chicago. This handoff summarizes the completed fresh-board assembly and sensor tests, and the user's next request. Read this before older starter documents.

## Copy this into the new local chat

> Continue my ECE395 Mopbot project in `C:\Users\jassu\UIUC\Class_Files\ECE395\Mopbot`. Read `docs/Mopbot_Continue_Remaining_Assembly_2026-11-08.md`, then the newest entries of `docs/Mopbot_Running_Handoff.md`. The fresh board already has working power, STM32, all three driver circuits, BMI270 and MMC5983MA. I want to solder the rest of the MAIN BOARD now. Inspect the ordered-board netlist/BOM and completed assembly records, determine what remains, and give me all remaining parts grouped by value/package with reference designators, followed by soldering order. Don't include purpose columns. Reuse existing firmware. Do not restart power/MCU/sensor assembly or confuse this board with damaged Board C. Keep optional/DNP parts separate. Do not change CAD or commit/push anything. If local files are accessible, continue directly instead of asking me to upload them.

## 1. Current goal and stopping point

The user asked to finish soldering the rest of the board after successful separate IMU and magnetometer bring-up. The remaining main-board BOM has NOT yet been audited or issued in this chat. Do that next using local files; do not guess references from memory.

The last firmware running was the revised MMC5983MA test. Last instruction was command 3 to shut off the sensor rail; the user has NOT explicitly confirmed completing that final shutdown. Before soldering, supply OFF, ST-LINK disconnected, all loads/external sources disconnected, and capacitors discharged. Do not depend on firmware shutdown as physical isolation for soldering.

Physical fresh-board label was provisionally D; user never explicitly confirmed the label. It is the board assembled and tested on 8 November. Old damaged Board C is set aside. Do not transfer old faults or repair instructions to the fresh board.

## 2. Preferences and scope

- Concise, practical instructions with complete functional assembly batches.
- Group solder lists by part value and package, listing all references and quantities. No purpose column.
- Give the soldering order after the grouped list; avoid tiny seven-part batches when a whole section can be assembled.
- Reuse existing test programs. Preserve earlier programs and working source folders.
- User operates soldering tools, supply, scope and CubeProgrammer. Never claim to have physically soldered/flashed/measured hardware.
- No CAD changes, new fabrication baseline, commits/pushes, orders, or messages to others requested.
- Main-board completion is the immediate goal. Remote ToF/cliff modules, robot mechanics, wiring, calibration and full-system software are separate tasks unless user includes them.

## 3. Source files and precedence

All relative paths below are under `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot`.

| Source | Use |
|---|---|
| `docs/Mopbot_Running_Handoff.md` | Canonical full history; newest stopping points first |
| `.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml` | Saved ordered-board bring-up baseline: values, refs, pin-to-net mapping |
| `procurement/2026-10-12-three-boards/DigiKey_cart_export.csv` | Ordered MPNs, packages and ratings; verify actual bags |
| `PCB/gerber_files/main_stm_board/` | Fabricated-board artwork reference |
| `PCB/main_stm_board/` | Design reference; may differ from ordered artwork; do not edit |
| `docs/Mopbot_Board_Bringup_Handoff_2026-11-02.md` | Ordered-board interface and TP mapping; old opening assembly status is historical |
| `docs/Mopbot_Firmware_Handoff.md` | Interfaces and firmware background |
| `docs/Mopbot_Fresh_Board_Power_First_2026-11-08.md` | Exact already-completed power batch |
| `docs/Mopbot_Left_Motor_Encoder_Assembly_2026-11-07.md` | Left driver/encoder assembly references |
| `docs/Mopbot_Right_Motor_Encoder_Assembly_2026-11-07.md` | Right driver/encoder assembly references |
| `docs/Mopbot_Pump_Driver_Assembly_2026-11-07.md` | Pump driver assembly references |
| `docs/Mopbot_Remaining_Parts_Audit_2026-11-02.md` | Older broader robot procurement audit, NOT a current empty-pad solder list |
| `PCB/reviews/2026-10-20_main_board_review/Mopbot_Main_PCB_Independent_Review_2026-10-20.md` | v2 review context; recommendations are not automatically authorized reworks |

Current user statements and actual installed parts take precedence over historical prose. Follow ordered fabrication artwork, not automatically newer CAD settings. In particular, `docs/Mopbot_New_Board_Assembly_Handoff_2026-11-08.md` starts with an OLD bare-board state and must not restart completed work. C40 was designated DNP; preserve that unless newer explicit evidence supersedes it. Preserve original R6/R7 population; do not silently apply review recommendations.

## 4. Completed assembly and physical tests

| Section | Current evidence |
|---|---|
| Input/protection and buck | Installed; 12 V input and approximately 3.37 V logic rail; scope and basic checks passed |
| U2 STM32G071RBT6 and SWD support | Installed; programming and initial MCU tests passed |
| U5/U6/U7 DRV8876 circuits | All three installed; unloaded/static/PWM tests passed |
| Left motor and encoder | Brief individual raised-wheel motor test passed, supply remained CV; recorded encoder delta 743 |
| Right motor and encoder | Brief individual raised-wheel motor test passed, supply remained CV; recorded encoder delta 832 |
| Pump channel | Unloaded PWM passed; actual pump/load test deferred for connector changes |
| U8 sensor power gate and shared I2C support | Installed and tested off/on; idle enabled TP6/17/19/13/14 reported approximately 3.3 V, supply CV |
| U4 BMI270 | Installed; eight ID reads, configuration upload/init/readback, stationary acceleration and tilt/rotation response passed |
| U3 MMC5983MA | Installed; identity/OTP/init, stationary and rotation response, sustained sampling and later repeat run passed at basic bring-up level; earlier intermittent NACK issue remains unexplained |

An unsoldered R21 pad caused a driver issue and was repaired. A subsequent direction/polarity issue was also repaired as a soldering issue; user then measured output pin 1 at 12 V, pin 2 at 0 V and TP21 at 3.3 V. These were resolved reports, not present faults. Do not prescribe repeating those repairs.

Sensor assembly batch already populated: U3, U4, U8; R10/R11 4.7 kOhm 0805, R51 100 kOhm 0805, R52 **100 Ohm** 0805; C14/C16 22 uF 16 V 1210; C15/C42 1 uF 25 V 0805; C17/C18/C19 100 nF 0805 (ordered 50 V). Do not list these as remaining. U3/C14/C17 were the last sensor additions after U4 was working.

Optional indicator D3/R9 and exact remaining connector/support population should be checked against current records or a photo if genuinely unclear. Earlier all-driver assembly instructions included encoder resistors R38-R45/J5/J6 and current filters R46-R48/C37-C39. R27/R33 were specifically excluded from that batch because they belong to the ToF interface. These are leads for the audit, not a substitute for checking every remaining reference.

## 5. Bench setup and useful test points

Latest sensor setup: bench supply **12 V, 50 mA limit**, through normal protected input J1. Motor/pump connectors J5/J6/J7 unplugged. Individual motor tests previously used 12 V, 0.25 A, but do not carry that setting into sensor work automatically. No external 3.3 V injection with U1/L1 installed.

Known-good ST-LINK serial prefix 55FF71065, firmware V2J48S7. Probe power output disconnected; VTref is a voltage-sense connection. An older probe had unreliable target-voltage/attachment behavior. CubeProgrammer: Normal/software-reset for programming with Verify + Run; reconnect **Hot plug** for observing live RAM without restarting it.

| Connection | Mapping |
|---|---|
| J3 | 1 VTref, 2 SWDIO, 3 GND, 4 SWCLK, 5 NRST; verify actual cable mapping |
| TP5 | GND, ordinary scope ground reference |
| TP6 | Main approximately 3.37 V logic rail |
| TP17 | PC12 sensor power-switch enable |
| TP19 | Switched sensor supply; user initially typed TP9 but explicitly corrected to TP19 |
| TP13 | PB8, shared SCL |
| TP14 | PB9, shared SDA |
| TP15 | PC6, BMI270 interrupt |
| TP16 | PC7, MMC5983MA interrupt |
| TP23 | PC8 shared driver enable; low during sensor tests |
| TP20/28/35 | PA8/9/10 actuator PWM; low during sensor tests |

Scope used Keysight InfiniiVision MSO-X 3024T, ordinary probes at x1. Ground clips to TP5 only. For I2C captures CH1=TP13, CH2=TP14, DC, 1 V/div, 100 or 500 us/div, edge trigger CH1 rising at 1.5 V, Single armed before command 2. Captured clock approximately 3.73 kHz, both signals near 0/3.3 V; no obvious stuck line in the photographed fragment. This is not a complete failing-transaction decode.

Equipment already available: DMM, current-limited supply, scope, microscope, JBC iron/JTSE hot air, Metcal PCT-100-11 preheater (dial position not measured board temperature), Manncorp MC302 oven. Paste Chip Quik SMDLTLFP/TS391LT250, low-temperature Sn42/Bi57.6/Ag0.4. Do not assume a generic high-temperature lead-free reflow profile or qualified mixed-alloy process.

## 6. Existing firmware: preserve and reuse

Under `firmware/`: `mcu_bringup_outputs_off`, `left_encoder_readonly`, `left_driver_unloaded`, `left_driver_static_unloaded`, `left_motor_burst`, `right_motor_burst`, `pump_driver_burst`, `bmi270_id_bringup`, `bmi270_motion_bringup`, `mmc5983ma_bringup`.

**Do not flash `motor_encoder_bench` onto the custom board:** it is a Nucleo program. Static-driver images can apply full output voltage and are for unloaded tests, not automatically safe with motors connected.

Sensor images are bare-metal HSI16/Cortex-M0+ diagnostics with actuators held off, fixed status RAM at 0x20000000, deliberate enable/sample/off commands and latched error shutdown. They have no automatic retry. Their compiled-code tests use register-transfer mocks, not physical I2C/timing validation. CPU halt can leave a sensor powered; use physical power isolation for soldering.

Agent ARM compiler launches previously failed with WinError 623 (Illegal System DLL Relocation). User's own PowerShell successfully executes `build.ps1`; don't spend a new session repeatedly trying alternate compiler installations. Python path `C:/Users/jassu/AppData/Local/Programs/Python/Python313/python.exe`. Build scripts locate CubeIDE ARM GCC. Require build/checker PASS before flashing modified images.

### BMI270 evidence

`firmware/bmi270_id_bringup`: magic 4D4F5049, eight correct ID 24hex reads at I2C address 68hex, power-off test passed.

`firmware/bmi270_motion_bringup`: magic 4D4F504A; official Bosch 8192-byte config upload, single init, settings readback and raw signed axes. User build 10800 flash bytes/128 status bytes, checker PASS. HEX SHA256 `9D6524D636B59D2FB07B5149391A8A768D40E1CAF73719BBE4764E5E3DE53B36`. Accel +/-4 g (8192 counts/g), gyro +/-500 degrees/s (65.6 counts/degree/s). Physical stationary ~0.995 g Z and small gyro, tilted X~0.332 g/Z~0.944 g, rotation Z gyro~11.9 degrees/s. Basic pass only; not calibration/self-test/interrupt validation.

### Latest MMC5983MA image

Path `firmware/mmc5983ma_bringup/build/mopbot_mmc5983ma.hex`.

Latest user build: 2280 flash bytes, 128 status bytes, checker PASS including >=20 simulated frames and no STATUS-clear writes.

- HEX SHA256 `A357CC0EADDDE31E0A8201CEE234BE059A8F5B96DC6BB5C1867201952E8AF829`
- BIN SHA256 `B9F6F1BA165B25E9CBD16070EAAEAC8ABCED9048178623946C5317AF9588D47F`

Read 0x20000000, size **0x80**, width **32-bit**. Command is ONE 32-bit word at **0x20000020**:

1. Write 1 from ready state 1: shared sensor power on, state 2. No sampling yet.
2. Write 2 from state 2: eight ID reads, OTP/init then sampling state 3.
3. Write 3: release bus and power off, state 4. Power-cycle for fresh trial.

Command 2 from state 1 does nothing; this caused one missing-waveform report and was corrected. Don't reset between commands 1 and 2.

| RAM address | Meaning / normal value |
|---|---|
| 0x20000000 | Magic 4D4F5047 |
| 0x20000008 | Fault 0 normal |
| 0x2000000C | Output-register consistency 1 |
| 0x20000010 / 14 | ProductID 30hex / eight correct reads |
| 0x2000001C | Stage: 4 measuring, 5 reading, 6 frame complete |
| 0x20000024 | State: 1 off-ready, 2 powered-waiting, 3 sampling, 4 off-done, 5 fault-off, 6 initializing |
| 0x20000028 | Sensor enabled latch 1 on, 0 off; physical rail must still be measured |
| 0x20000040 / 44 / 48 | Signed centered X/Y/Z |
| 0x2000004C / 50 / 54 | Raw 18-bit X/Y/Z |
| 0x20000058 | Sample count |
| 0x20000068 | Frame sequence, even means complete |
| 0x20000070 | Last bus register |
| 0x20000074 | Initialization writes completed, 1 |

Fault codes decimal: 1 exception, 2 output mismatch, 3 bus not idle, 4 SCL timeout, 5 write-address NACK, 6 register-byte NACK, 7 read-address NACK, 8 wrong ID, 9 data NACK, 10 OTP not ready, 13 measurement timeout. See README for full RAM map.

Latest implementation: address 30hex, ID register 2Fhex expected 30hex, OTP status bit4 required. BW00/all axes/continuous off, initial SET, AutoSR, one-shot TM_M per frame, bounded done polling, seven data bytes unpacked MSB-first into 18-bit axes, subtract 131072. Sensitivity 16384 counts/G. Interrupts disabled. Shared BMI rail powers too but this image does not configure BMI after cold boot.

## 7. MMC intermittent failure history: retain this caveat

Initial physical image: eight good ID reads and initialization, then three samples before fault5 at optional STATUS08 clear. Repeat failed after seven samples with fault6 during the same clear. Firmware intentionally turns the shared rail off on error: **TP19 dropping was a response to fault, not proof of a supply-origin fault**. Supply stayed CV.

Removed unnecessary post-read write-one-to-clear STATUS08 transaction because next TM_M resets measurement-done and interrupts are disabled. Kept error shutdown/no retries. That change did not immediately solve it: revised image later failed after 19 samples with fault5 at register00 pointer transaction; last Y/Z raw both 3FFFF were suspicious all-ones data. No root cause established.

Command1-only power held: TP6/17/19/13/14 all reported approximately 3.3 V. Scope later attached, and sampling continued through 1062 ->1278, then3169 and ultimately4122 samples with no fault. No solder reflow/repair reported during that improvement. Scope loading, intermittent solder/contact, contamination or signal disturbances are possibilities only, not diagnosed causes. Do not claim hardware or firmware root cause resolved.

Requested horizontal rotation snapshots (signed centered counts):

| Capture | X | Y | Z | Samples |
|---|---:|---:|---:|---:|
| First | -2324 | 5108 | 5455 | 3428 |
| Second | -456 | 5797 | 5594 | 3713 |
| Third | 1164 | 4373 | 5833 | 4122 |

This demonstrates basic magnetic response, not calibrated heading or exact measured 90-degree rotations.

After requested shutdown/cold-start/probes-removed repeat, user supplied 'after2minutes' screenshot: fault0,state3,sensor1,ID30/eight good reads,init1,**1318 samples**,sequence0A4Chex even. XYZ -84/5613/5881. Lower uptime/sample count supports restart; exact physical powercycle/probe removal and shutdown voltage were not separately confirmed. Basic repeat run passed. No solder rework indicated now; record intermittent issue for later integration testing.

Both sensors work separately. Combined IMU+mag sampling, interrupts, heading/calibration, motor-noise susceptibility and long-term reliability remain untested.

## 8. Pump and damaged-board boundaries

Pump is Adafruit product1150, 12 V peristaltic pump; loaded test deferred by user for connector modification. Don't restart it automatically while finishing assembly. No revised connector choice finalized here.

Board C historical damage: live scope ground wire contacted buck SW/C6 pad2, spark, logic rail low resistance; U1/L1 removed and short remained. It was set aside. Old U7 pad3/4 jumper repair is also Board C history. Do NOT implement these removals/repairs on the working fresh board.

## 9. Immediate work for the new assistant

1. Read this and canonical recent history; check applicable local AGENTS instructions.
2. Confirm files are locally accessible, then audit all main-board refs against already assembled batches using saved netlist/ordered BOM/artwork.
3. Identify exact remaining active parts, passive support, connectors, optional items and DNP separately. Don't equate the broad procurement audit with installed population.
4. Issue remaining parts grouped by value/package, quantity and refs, plus practical soldering order. User wants to finish the main board in a full batch. Ask only a narrow question/photo if actual remaining population cannot be inferred.
5. Supply/ST-LINK/loads disconnected before soldering. Follow assembly with visual/continuity/resistance checks before controlled power. Reuse outputs-off/sensor programs as appropriate; new interfaces may need separate non-actuating test firmware only after determining their circuits.
6. Update `docs/Mopbot_Running_Handoff.md` as progress occurs. No CAD/Git/order actions.

