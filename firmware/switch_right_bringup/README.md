# Right switch input test � J16

Flash `build/mopbot_switch_right.hex` for **J16**. Build with `./build.ps1`.

User reports buying Panasonic EVQ-P0D07K. Three self-contained STM32G071RBT6 diagnostic images are provided, following the existing command/RAM workflow. Board has TWO bumper inputs and ONE start/pause input, not three bumper-position inputs. Pressing any switch in these programs only changes diagnostic state/counters: no motors/pump are started, including by the J17 start/pause test.

## Switch and wiring

EVQ-P0D07K is a normally-open momentary SPST switch with terminals A/B. Manufacturer rating10uA at2V DC through50mA at30V DC covers the main-board nominal3.37V/10kOhm (~0.337mA) dry-contact circuit. Actual contact reliability and mechanical support require physical checks. This replaces the previously proposed NKK part for this user's purchased switches; do not change main-board parts or CAD.

With ALL sources disconnected, verify each loose switch reads open at rest and near the shorted-probe resistance when pressed. Wire across its two switch terminals; polarity is immaterial. Prevent the metal switch leads or exposed jumper sockets from shorting adjacent pads and support the switch so finger force does not pull PCB wiring.

| Test | Header | Header pin1 | Header pin2 | MCU input |
|---|---|---|---|---|
| Left bumper | J15 | One switch terminal | Other switch terminal, GND | PC2/U2-15, through R36 |
| Right bumper | J16 | One switch terminal | Other switch terminal, GND | PC3/U2-16, through R37 |
| Start/pause | J17 | One switch terminal | Other switch terminal, GND | PD9/U2-41, through R50 |

Header pin1 is the raw active-low signal, NOT a supply pin. No external3.3V/5V/12V connection to the switch. The board already has10k pullups and1k/100nF filters, so these programs use GPIO inputs with NO internal pulls. At rest raw input is normally nearTP6; pressed input is nearGND. A disconnected switch also reads released/high, so this test is not comprehensive cable-fault detection.

Power OFF and disconnect ST-LINK before wiring/moving contacts. For initial testing connect only the selected switch; keep motors, pump, ToF and cliff modules unplugged. Use short secure two-wire jumpers for bench tests. If later crimping the main-side connectors, use JST XHP-2 housing and BXH-001T-P0.6 contacts from the ordered BOM.

## Separate folders and images

| Test | Folder under firmware | Flash file within folder | Magic at0x20000000 |
|---|---|---|---|
| Left/J15 | switch_left_bringup | build/mopbot_switch_left.hex | 4D4F5061 |
| Right/J16 | switch_right_bringup | build/mopbot_switch_right.hex | 4D4F5062 |
| Start/pause/J17 | switch_start_bringup | build/mopbot_switch_start.hex | 4D4F5063 |

Each folder has its own main.c/config.h/linker/build.ps1/check_image.py/README and HEX/BIN/ELF. Existing firmware is preserved. Independently verified the header-to-series-resistor and resistor-to-MCU paths using the saved ordered-board netlist, then matched physical MCU pins to the owning firmware pin contract. Raw auxiliary bitmask shows all three inputs, but only the selected input produces debounced events/counters in each program.

## Test workflow — start with left/J15

1. Supply and ST-LINK disconnected while attaching switch to J15; inspect and continuity-check wiring. Leave all actuator/remote sensor harnesses unplugged. Use the established protected J1 bench input12V/50mA, probe power outputs disconnected, known-good ST-LINK by function with VTref sense/commonGND. Stop on sustainedCC, rail collapse or abnormal heat; do not increase the limit blindly.
2. Flash matching HEX with Verify+Run, reconnect Hotplug, read0x20000000,size0x80,width32bit. Baseline: correct magic, fault0, outputs_ok1,state1, selected raw_level1 with switch released. Position1/port43hex('C')/pin2 for left, position2/port43hex/pin3 for right, position3/port44hex('D')/pin9 for start.
3. Write ONE32-bit word1 at0x20000020. Expected state2/input-ready, raw_level1 released, counters0. No debouncing/counting has started yet. If desired black meterTP5: selected headerpin1 nearTP6 at rest and near0V when pressed. Release it before the next step. Do not move jumpers live.
4. Write2 at0x20000020 without resetting. State3 monitors at a nominal1ms polled interval and debounces both edges for20ms. With switch released for at least20ms, armed=1/stable_valid=1, raw_level=1/debounced_level=1/pressed=0. If held when monitoring starts, no false initial press is counted: release stably first to arm.
5. Press and hold about1second; refresh RAM. Expect raw_level0/debounced_level0/pressed1, press_count1, release_count0, press_active1. Holding must NOT keep incrementing press_count; held_ms increases approximately. Release, wait>20ms and refresh: raw/debounced1, pressed0, release_count1, press_active0. held_ms retains the last accepted hold duration.
6. Perform five deliberate press/release cycles TOTAL, each press/release lasting at least~0.2seconds. Expect press_count5 and release_count5 after the fifth release, no fault and no extra counts from a held button. Raw edge count can exceed accepted events because it includes sampled bouncing; the physical input RC may hide much of the contact bounce. Compare actual manual presses with counters.
7. If counting looks correct, leave released for about30seconds, refresh and confirm counts did not increase spontaneously and samplecount advances. At this stage we are checking contacts/pins/basic debounce, not doing collision latency or mechanical lifetime qualification.
8. Write3 at0x20000020. Expected state4, no further sample/counter updates. Raw debug levels continue to update; debounced state/counters/last hold remain frozen. This is not a robot start/stop command and does not physically isolate the board. Turn supplyOFF and disconnectST-LINK before changing to J16 or J17 and its matching HEX. Repeat the same steps for each switch.

Commands are retained in RAM for visual confirmation. Command2 directly from state1 does nothing. Reset/powercycle after stop or latchedfault to begin again with zero counters. No auto-reset/count clearing while monitoring, no auto-repeat and no actual robot start/pause/motion logic.

## RAM map — hexadecimal offsets from0x20000000

| Offset | Meaning |
|---|---|
| 00 | Test-specific magic |
| 04 | Approximate polled tick_ms |
| 08 | Fault:0normal,1exception,2unexpected GPIO output/mode/pull state |
| 0C | outputs_ok1: register/latch consistency, not measured physical outputs |
| 10 | Position1left/2right/3start |
| 14 | Port ASCII43hex=C or44hex=D |
| 18 | Pin number2/3/9 |
| 1C | Stage1waitingstableinitialrelease;2released/armed;3acceptedpressactive |
| 20 | Command, one32-bit word |
| 24 | State1bootready;2inputready;3monitoring;4stopped;5fault |
| 28 | Raw selected GPIO level1released/0pressed; updates even when stopped |
| 2C | Debounced GPIO level1released/0pressed; interpret after stable_valid1 |
| 30 | Pressed flag1pressed/0released; initial estimate before stable_valid1 |
| 34 | Accepted press count |
| 38 | Accepted release count, only for a counted press |
| 3C | Sampled raw edge count; may include contact bounce |
| 40 | Candidate raw level |
| 44 | Candidate last-change tick |
| 48 | Last accepted press tick |
| 4C | Last accepted release tick |
| 50 | Held duration ms, updates while countedpressactive; retained after release |
| 54 | Sequence: odd updating, even completed sampled record |
| 58 | Sample count, advances while monitoring even with no presses |
| 5C | Raw input bitmask: bit0J15,bit1J16,bit2J17;7 means all high |
| 60 | Armed1 after stable initial release;0 means release before events can count |
| 64 | stable_valid1 once the initial level is stable20ms |
| 68 | Counted press_active1 until accepted release |
| 6C | Debounce milliseconds20decimal=14hex |
| 70 | Nominal sample period1ms |
| 74 | Monitoring start tick |
| 78 | Last accepted event:0none,1press,2release |
| 7C | Reserved0 |

CubeProgrammer numbers are hex: held_ms3E8hex=1000ms; counts5 are5. Samples and timestamps wrap naturally at32bits. This software uses unsigned elapsed-time subtraction so debounce/hold calculations survive tick wrap. Polled SysTick and debug operations are not a measured timing guarantee.

## Verification and scope

Build.ps1 uses installed CubeIDE ARM GCC, warnings as errors, fixed128byte status, and Python313 compiledARM checks. Checks validate vector/HEX/BIN/status integrity, independent board pin contract, actual compiled GPIO/debounce control flow, noisy press/release suppression, five counted cycles, long hold without auto-repeat, initial heldbutton release-before-arm, correct selectedinput and rejection of otherinput transitions, timerwrap, stop/fault/exception behavior, no internal input pulls and no actuator/sensor output assertions. The tests mock input levels and time; they do not establish physical switch reliability, actual bounce/latency, force/travel or wire retention. Rebuild in the desired folder with `./build.ps1`, requirePASS before flashing modified code.

All motor/PWM/sleep outputs, local sensor gate, ToF shutdowns and cliff emitter controls remain low. SWD is preserved. No ADC/I2C/PWM peripheral is started. Faults latch and do not rearm on commands1/2. An unplugged NO switch reads released; no collision avoidance or fail-safe cable detection is implemented. This is a bench input diagnostic, not complete robot firmware.

Manufacturer sources for the purchased switch:
- Model/rating: https://na.industrial.panasonic.com/products/switches-encoders-interface-devices/switches/lineup/light-touch-tactile-switches/series/79330/model/79471
- Circuit/mechanical drawing: https://industrial.panasonic.com/cdbs/www-data/pdf/ATK0000/ATK0000C410.pdf

No CAD/Git changes or physical flashing/measurements performed by the assistant. Previous sensor tests preserved.
