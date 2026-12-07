# Right cliff test � J14

Flash `build/mopbot_cliff_right.hex` for **J14**. Build with `./build.ps1`.

User confirmed Pololu QTRX-HD-01A, item4401, analog sensor. These are individual diagnostic programs for the custom STM32G071RBT6 main board. They do not operate motors/pump or decide whether the robot can safely move. Existing test firmware is preserved.

## Separate images

| Test | Main header | Folder under firmware | HEX within folder | RAM magic | ADC / CTRL |
|---|---|---|---|---|---|
| Left | J13 | cliff_left_bringup | build/mopbot_cliff_left.hex | 4D4F5043 | PA2/ADC2, PC0 |
| Right | J14 | cliff_right_bringup | build/mopbot_cliff_right.hex | 4D4F5046 | PA3/ADC3, PC1 |

Both folders are self-contained with main.c, config.h, linker script, build.ps1, compiled-image checker and this guide. Each image controls only its selected emitter; the other cliff emitter, all three ToF shutdown signals, local sensor power gate and all actuator outputs remain low. ToF and local-sensor programs are not suitable for this analog test.

## Wiring — all power disconnected first

Turn the supply OFF and disconnect ST-LINK, all ToF modules, motors, pump and other remote devices before moving wires. Connect only one cliff module using short approximately10–20cm jumper wires. Follow printed sensor labels, not the physical arrangement of a straight four-pin connector: this HD board has four pads arranged as two pairs.

| J13 or J14 pin | Pololu label |
|---|---|
| 1 | VCC |
| 2 | GND |
| 3 | OUT |
| 4 | CTRL |

Power sensor VCC from main-board pin1, approximately the established3.37V TP6 rail. No separate5V supply or other external logic power. Sensor analog OUT must stay within the MCU supply range. A main-side JST4 harness, if later crimped, uses XHP-4 and BXH-001T-P0.6 contacts; bench jumper wires are sufficient for this initial test if secure and correctly mapped.

Check each end-to-end wire with the meter, ground continuity, sensor-header joints and no adjacent-wire short. Verify pin1 from square PCB pad/net, not a mirrored view. The saved main-board pin map is independently checked by the compiled-image checker: J13-3→U2-19/PA2/ADC2, J13-4→U2-13/PC0; J14-3→U2-20/PA3/ADC3, J14-4→U2-14/PC1. VCC/GND mapping is common to both.

## First powered test — left/J13

1. Use the established normal protected J1 input: supply output OFF while attaching,12V/50mA limit, no loads/ToF/other cliff module attached. Enable and confirm CV, stable TP6 and no abnormal heat. Stop on sustainedCC/rail collapse/abnormal heat; do not raise the limit blindly. Connect the known-good ST-LINK by function with VTref sense and commonGND, probe power outputs disconnected.
2. Flash the leftHEX with Verify+Run, then reconnect Hotplug to inspect RAM without restarting it. Read0x20000000,size0x80,width32bit. Baseline: magic4D4F5043,fault0,outputs_ok1,state1,emitter_on0,adc_ready0,channel2/controlpin0/position1. Right image instead has magic4D4F5046/channel3/controlpin1/position2.
3. Write ONE32-bit word1 at0x20000020. The firmware enables/calibrates the ADC, waits for ready/channel-selection handshakes, and enters state2 with adc_ready1. No sampling or emitter pulse yet. Black meterleadTP5: sensorVCC nearTP6, CTRL near0V; OUT may be nearVCC or lower depending on ambient IR. Confirm CV. The infrared emitter may not be visible to your eye.
4. Write ONE32-bit word2 at0x20000020 without resetting. State3 begins emitter-off/on pairs. Each pair holds CTRL low10ms, averages16 ADC conversions, drives selectedCTRL high10ms, averages16 more conversions, then drivesCTRL low again. Pairs start about100ms apart with polled timing; the emitter stays off between pairs. No high-frequency dimming pulses are used. Ten milliseconds off exceeds Pololu's >=1ms emitter-off requirement and provides initial margin for the main100k/10nF output network; actual settling remains a physical check.
5. Hold a broad matte white card about10mm below the optical face, without touching live conductors. Read0x80 RAM after several seconds. Require fault0/state3/adc_ready1 and advancing pair count at0x2000003C. Off_mean is at0x20000030, on_mean at0x20000034, signed off-minus-on delta at0x20000038. With a reflective nearby card, on_mean normally decreases relative to off_mean, so delta is positive. No exact count/threshold is assumed.
6. Move the card away to open space (well beyond the useful reflection range, not just a couple millimetres farther) while keeping sensor/jumpers secured; compare another snapshot. Usually on_mean rises and delta decreases. External sunlight/IR, black/reflective materials and angle affect readings. Hold the robot/board safely at the bench; this test requires no driving near a real stair edge.
7. If those responses look sensible, keep the sensor and wiring stationary for at least2minutes, then readRAM again for advancing samples/fault0. Before deciding any cliff threshold, later record light/dark/glossy intended flooring at actual installed height and nofloor, along with ambient/emitter-off readings. These diagnostics do not implement an automatic safety threshold or validate stopping distance.
8. Write3 at0x20000020. Expect state4/emitter_on0/fault0 and no further sampling. BothCTRL pins are low. ADC can remain enabled but idle, sensorVCC remains powered: command3 is NOT physical isolation. Turn supplyOFF and disconnectST-LINK before moving jumpers. Repeat with right/J14 and its matching image.

Commands stay visible in RAM. Command2 from state1 does nothing. Stop/fault require a reset/powercycle for a fresh test. The emitter toggles only during command2 sampling; a meter may average its pulses. If needed later, scope selectedCTRL againstTP5 to see the low/high/low pattern; connect/secure probes with poweroff first, and ground only to confirmedGND. CPU halt can freeze an emitter high during a pair, so use physical supplyOFF for immediate shutdown.

## RAM map — hexadecimal offsets from 0x20000000

| Offset | Meaning |
|---|---|
| 00 | Magic, table above |
| 04 | Approximate polled milliseconds |
| 08 | Fault0 normal; decimal codes below |
| 0C | outputs_ok1: expected GPIO modes/latches, not measured physical outputs |
| 10 | ADC channel2 left /3 right |
| 14 | CTRL portC pin0 left /1 right |
| 18 | Position1 left /2 right |
| 1C | Stage0 waiting;1 ADC initialization;2 emitter-off dwell/read;3 emitter-on dwell/read;4 pair complete |
| 20 | Command, one32-bit word |
| 24 | State1 boot/off-ready;2 ADC-ready/waiting;3 paired sampling;4 stopped;5 fault/emitter-off;6 initializing |
| 28 | emitter_on software latch0/1; normally0 between pairs |
| 2C | adc_ready1 after initialization; retained after stop/fault for diagnosis |
| 30 | Emitter-off mean, raw12-bit ADC counts0..4095 |
| 34 | Emitter-on mean, raw12-bit ADC counts0..4095 |
| 38 | Signed32-bit off_mean minus on_mean; may be negative |
| 3C | Completed pair count, should increase |
| 40 /44 | Off minimum / maximum within latest16-conversion batch |
| 48 /4C | On minimum / maximum within latest16-conversion batch |
| 50 | Sequence: odd updating, even completed pair record |
| 54 | Latest pair tick |
| 58 | Last individual ADC sample |
| 5C | Total individual conversions,32 per completed pair, may advance during a pair |
| 60 | ADC_ISR snapshot |
| 64 | ADC_CR snapshot |
| 68 | ADC calibration factor0..127 |
| 6C | ADC_CHSELR snapshot:4 left,8 right |
| 70 /74 | Off/on settling milliseconds,10 each |
| 78 | Average count,16 decimal (10hex) |
| 7C | Nominal pair-start interval,100ms decimal (64hex) |

CubeProgrammer displays hexadecimal: ADC count0xC00=3072, count0x400=1024, samplecounter0x64=100pairs. For an approximate voltage use counts/4095 * measuredTP6voltage. Firmware reports raw counts and does not assume3.3V for an unmeasured ADC reference, measure VREF internally, or claim calibrated voltage accuracy. Compare completed records; sampling/DR/debug snapshots are asynchronous.

Fault codes (decimal):1 unexpectedexception;2 output-mode/latch mismatch;3 ADC calibration timeout;4 ADC ready timeout;5 channel-configuration ready timeout;6 conversion timeout;7 ADC overrun. All waits are bounded20ms in the polled clock, all faults latch emitter-off and no automatic retry/rearm. A white/dark/no-target reading, saturated count or disconnected module is NOT automatically a firmware fault. The main100k pull-up can make an unpluggedOUT read high; these images do not diagnose every wire break. Data from the last completed pair remains after a fault.

## Source and verification

Own bare-metal diagnostic code; ADC register offsets/fields checked against ST CMSIS stm32g071xx.h and stm32g0xx_ll_adc.h. ADC reset, synchronousHCLK/4 clock4MHz under resetHSI16, regulator stabilization1ms, calibration and1ms postcalibration wait,12-bit/rightaligned/singlechannel bitmask sequence,160.5-cycle acquisition, polling with no DMA/interrupts. The longest acquisition time helps with the output network; no physical settling/accuracy qualification follows merely from these settings.

Build.ps1 locates installed CubeIDE ARM GCC and Python313, compiles with warnings as errors, exportsHEX/BIN/ELF, runs meaningful compiledARM/mock checks and printsSHA256. Checks cover image/vector/status, independently checked savedboardpin contract, actual ADC setup/calibration/channel/ready/conversion register sequence,20averagedoff/onpairs, signednegative delta, min/max, emitter selection/no actuation, stop/no sampling, failedcalibration/ready/channel/conversion/overrun and output/exception shutdown/no rearm. Mock tests are not physical ADC/sensor/optical/timing validation. Each folder has its own checker. Run `./build.ps1` there to rebuild and requirePASS before flashing modified code.

Primary references:
- Pololu4401 specifications, pinout and CTRL behavior: https://www.pololu.com/product/4401
- Pololu board schematic: https://www.pololu.com/file/0J1558/qtr-qtrx-qtrxl-hd-md-reflectance-sensor-array-schematic.pdf
- ST device registers: https://github.com/STMicroelectronics/cmsis-device-g0/blob/master/Include/stm32g071xx.h
- ST ADC sequencing/timing definitions: https://github.com/STMicroelectronics/stm32g0xx-hal-driver/blob/master/Inc/stm32g0xx_ll_adc.h

No CAD/Git changes or physical flashing/tests performed by the assistant. Existing individualToF passes remain valid; leave ToF harnesses disconnected for these first cliff tests.
