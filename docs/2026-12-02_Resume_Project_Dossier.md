# Mopbot: autonomous mopping robot main controller board — project dossier

**Course:** UIUC ECE 395 (advanced digital/hardware projects lab)
**Dossier date:** 2 December 2026
**Scope of this document:** the custom STM32 main board (schematic, PCB, fabrication, assembly, bring-up and test firmware). The full robot firmware is being written by a teammate and is outside this scope.

---

## 1. Summary

Mopbot is a small autonomous floor-mopping robot. I designed its 140 × 80 mm, 2-layer main controller PCB in KiCad 10 around an STM32G071RBT6 microcontroller. The board takes a 3S Li-ion pack through a fuse, reverse-polarity P-FET and TVS clamp. An LMR51430 buck converter makes a 3.394 V logic rail. Three DRV8876 H-bridges drive two wheel gearmotors and a peristaltic pump. The board also connects three VL53L0X time-of-flight sensors, two analog cliff sensors, a BMI270 IMU, an MMC5983MA magnetometer, bumpers and a start button.

The board was fabricated from my Gerbers and hand-assembled with a stencil. I then brought it up one subsystem at a time with 23 purpose-built bare-metal diagnostic programs. Each program reports over UART or a fixed RAM status block read over SWD. Each was checked before flashing by running the compiled ARM image against modeled peripherals.

**Status line (2 Dec 2026):** Designed → fabricated → assembled (two boards populated; Board C damaged during probing and set aside; Board D is the working board) → **bench-tested on a current-limited 12 V supply with the wheels raised**. Passing on hardware: power rail, MCU/SWD, UART TX, all three ToF sensors together, bumpers and start button, both wheel drivers and motors with direction fixed in firmware, left encoder, pump drive. Earlier separate passes: BMI270 and cliff sensors. **Known faults, deferred:** magnetometer broken, pump current sense invalid, right encoder miscounts in one test step. **Not done:** battery operation, floor driving, integrated full-firmware run.

---

## 2. Specifications

Values marked "(calc)" are design-time calculations from component values and datasheet parameters. "(meas)" values were measured on the bench. "(design)" values are set by the schematic, layout or firmware.

| Parameter | Value | Basis |
|---|---|---|
| Microcontroller | STM32G071RBT6, LQFP-64, 128 KB flash | design |
| Core clock used by test firmware | HSI16, 16 MHz | design |
| Board size | 140.0 × 80.0 mm (single rectangular outline) | design (PCB file) |
| Layers / thickness / copper | 2 copper layers, 1.6 mm FR-4 (1.51 mm core), 1 oz | design (PCB stackup; 1 oz from fab selection notes) |
| Footprints on PCB | 166 (54 R, 46 C, 32 TP, 15 J, 8 U, 4 H, 3 D, 1 each Q, SW, L, F) | design (PCB file) |
| Populated references per board | 129 (C40 DNP; test points and mounting holes have no part) | design (procurement audit) |
| Schematic | 10 sheets: root plus 9 active children | design |
| Nets / pin-to-net entries | 118 nets, 462 pin-to-net entries | design (KiCad XML netlist) |
| Pads | 561 total: 442 SMD, 115 plated through-hole, 4 non-plated | design (PCB file) |
| Routing | 3,121 track segments, 4,930 mm total (3,189 mm top, 1,742 mm bottom); GND zone on both layers | design (PCB file) |
| Track widths used | 0.2 mm (3,694 mm of track), 0.5 mm (684 mm), 2.0 mm (300 mm), 1.0 mm (130 mm), 0.25 mm (108 mm), others < 15 mm | design (PCB file) |
| Vias | 379: 355 × 0.6/0.3 mm, 24 × 0.8/0.4 mm | design (PCB file) |
| Drill | 494 plated holes (8 tool sizes, 0.30–1.78 mm), 4 non-plated 3.2 mm mounting holes | design (drill report) |
| Input source (intended) | 3S1P protected Li-ion, 10.8 V nominal / 12.6 V full, 2.2 Ah | design |
| Input source (all testing so far) | 12.0 V current-limited bench supply | meas |
| Input protection | 3 A MINI blade fuse, P-FET reverse-polarity switch (DMP3007LK3 in CAD; DMP3010LK3 purchased) with 12 V zener gate clamp, SMBJ15A TVS | design |
| Logic regulator | TI LMR51430 buck, 500 kHz forced-PWM version, 6.8 µH inductor | design |
| Logic rail setpoint | 0.600 V × (1 + 47.5 k / 10.2 k) = 3.394 V nominal; 3.338–3.451 V from reference and ±0.1 % resistor limits only | calc |
| Logic rail measured | about 3.37 V at TP6 on Board D | meas |
| Buck enable (UVLO) thresholds | 10.45 V rising / 9.20 V falling typical (R6 100 k / R7 13.3 k) | calc |
| Motor/pump drivers | 3 × TI DRV8876 (HTSSOP-16 with exposed pad), PH/EN mode, one shared nSLEEP | design |
| Driver current limit (ITRIP) | 1.131 A per wheel, 0.771 A pump | calc |
| PWM | 20 kHz, TIM1 CH1/CH2/CH3, ARR 799 at 16 MHz | design |
| Current sense | DRV8876 IPROPI into 1.5 kΩ (wheels), 2.2 kΩ (pump); 1 kΩ / 10 nF RC to ADC | design |
| Supply sense | ×11 divider (100 k / 10 k) with 10 nF to PB12 / ADC ch16 | design |
| Wheel motors | Cytron SPG30E-GR131 gearmotors with quadrature encoders (0.4 A rated, 1.2 A stall per selection notes) | design |
| ToF sensors | 3 × VL53L0X breakouts (Adafruit 3317) on I2C2 PB10/PB11, 2.2 kΩ pull-ups, 100 kHz | design |
| Cliff sensors | 2 × Pololu QTRX-HD-01A analog reflectance (4401) | design |
| IMU / magnetometer | BMI270 (0x68) + MMC5983MA (0x30) on I2C1 PB8/PB9, switched rail via TPS22919 load switch | design |
| Debug | 5-pin SWD header (J3), 3-pin UART header (J4, USART2 115200 8N1) | design |
| Test points | 32 × 2.0 mm pads | design |

---

## 3. Architecture

### 3.1 Block diagram (text)

```text
 Battery/bench ─J1─ F1 3A ─J2 switch loop─ Q1 P-FET (reverse-polarity) ─┬─ VBAT_PROTECTED
                                                    D2 SMBJ15A TVS ─────┤   (C2 470 µF + C21/C27 220 µF + C32 100 µF bulk)
                                                                        │
         ┌──────────────────────────────────────────────────────────────┼────────────────────┐
         │                                                              │                    │
   R2/R3 ×11 → PB12 ADC     U1 LMR51430 buck → +3.3 V rail (3.394 V)    U5 DRV8876 ─ J5 left wheel
                                   │                                    U6 DRV8876 ─ J6 right wheel
                                   │                                    U7 DRV8876 ─ J7 pump
                                   ▼                                       ▲  PA8/PA9/PA10 PWM (TIM1)
                         U2 STM32G071RBT6  ────────────────────────────────┘  PD0/PD1 PH, PC8 shared nSLEEP
                          │  │  │  │  │                                       PB13/PD4/PD8 nFAULT
                          │  │  │  │  └ USART2 PD5/PD6 → J4 UART            PA5/PC4/PC5 IPROPI → ADC
                          │  │  │  └─── SWD PA13/PA14 → J3
                          │  │  └────── I2C2 PB10/PB11 → J8/J9/J12 ToF (XSHUT PC9/PC10/PC11, INT PB0/PB1/PB5)
                          │  └───────── I2C1 PB8/PB9 → BMI270 + MMC5983MA (rail switched by U8 from PC12)
                          └──────────── PA2/PA3 ADC cliff in, PC0/PC1 cliff emitter enable (J13/J14)
                                        PC2/PC3/PD9 bumper L/R and START (J15/J16/J17), PA0/PA1 TIM2 + PA6/PA7 TIM3 encoders
```

### 3.2 Schematic hierarchy

| Sheet | Contents |
|---|---|
| 01 Power input | J1 battery input, F1, J2 main-switch loop, Q1 reverse-polarity P-FET with D1 zener and R1, D2 TVS, bulk and ceramic input capacitors, battery-sense divider |
| 02 3V3 regulator | U1 LMR51430, C6 bootstrap, L1, R4/R5 feedback, R6/R7 enable divider, C40 feed-forward (DNP), output capacitors, D3 power LED |
| 03 MCU and debug | U2 STM32G071RBT6, decoupling, NRST with SW1 reset, J3 SWD, J4 UART, J17 start button filter |
| 04 Wheel motor drivers | U5/U6 DRV8876, VREF dividers, IPROPI resistors, nFAULT pull-ups, encoder pull-ups and series resistors, J5/J6 |
| 05 Pump driver | U7 DRV8876 with PH tied high (one direction), J7 |
| 07 IMU | U8 TPS22919 load switch, BMI270, MMC5983MA, local 4.7 kΩ I2C pull-ups |
| 08 ToF interfaces | J8/J9/J12, shared I2C2 with 2.2 kΩ pull-ups, per-sensor XSHUT and INT |
| 09 Cliff interfaces | J13/J14 analog inputs with 100 kΩ / 10 nF, emitter enables |
| 10 Bumper inputs | J15/J16 active-low inputs, 10 kΩ pull-ups, 1 kΩ / 100 nF debounce RC |

A sheet named `06_safety_enable` (a separate hardware arm/E-stop circuit) exists in the folder but is not instantiated. The built board uses the single shared nSLEEP line plus the maintained power switch.

### 3.3 Firmware architecture (board test firmware)

- Register-level C (no vendor HAL), built with the STM32CubeIDE 2.2.0 ARM GCC toolchain with warnings as errors, own linker script and startup code.
- One self-contained program per subsystem. Each one:
  - keeps all actuators off unless the test is about that actuator;
  - writes a status struct with a 32-bit magic word at 0x20000000, so SWD can read state if the UART is silent;
  - prints human-readable UART lines that a Python (pyserial) monitor logs to timestamped files.
- Hardening used in every later program:
  - sets VTOR = 0x08000000 explicitly;
  - checks that SysTick interrupts arrive and falls back to polling COUNTFLAG if they don't;
  - runs the IWDG watchdog at about 1 s (prescaler code 3, reload 999);
  - has a HardFault handler that prints a fault message;
  - prints the reset cause at boot.
- Actuator tests also add software interlocks. The program stops at once on a START press, a bumper, nFAULT, VIN sag, an over-current reading, a stall or an ADC failure, then enforces a 2 s cooldown.

---

## 4. Detailed technical sections

### 4.1 Power entry and protection

- **Path:** J1 → F1 (3 A blade fuse) → J2 (external maintained switch loop; both pins are on the positive side) → Q1 P-channel MOSFET in reverse-polarity configuration. D1 (BZT52C12, 12 V zener) clamps gate-source, and R1 is 10 kΩ. D2 SMBJ15A sits across the protected bus.
- **Bulk capacitance on VBAT_PROTECTED:** C2 470 µF, C21 220 µF, C27 220 µF and C32 100 µF electrolytics, about 1 mF total, plus 10 µF 2220 and 100 nF ceramics.
- **Purchased Q1 differs from the CAD:** the cart has DMP3010LK3-13; the schematic has DMP3007LK3. A design review found its ratings adequate. It is not recommended for new designs and has no gate ESD diode, so it is recorded as an assembly note.
- **Inrush (open):** design review flagged switch-on inrush into about 1 mF as the main power-up risk on a protected pack. It could trip the pack protection or fatigue the fuse. It is untested because no battery has been used yet. A gate-RC soft start or eFuse is listed for a next revision.

### 4.2 3.3 V regulator: why the buck was changed before ordering

- **Problem:** the original design used a TPS54302 with 45.3 k / 10 k feedback, which gives 3.296 V nominal. The full-temperature reference limits give 3.161–3.435 V. The Cytron encoders are specified at 3.3–5 V and are powered from this rail, so the design could not guarantee encoder operation. Meanwhile the VL53L0X AVDD maximum is 3.5 V, which limited raising the rail.
- **Analysis:**
  - Changing only R4 to 47 k at 1 % gave 3.258–3.541 V, which still misses the encoder minimum and can exceed the ToF maximum.
  - Changing the regulator to an LMR51430 (0.600 V reference) with 0.1 % 47.5 k / 10.2 k feedback gives 3.394 V nominal, 3.338–3.451 V from reference and resistor tolerance alone.
- **Fix applied:**
  - U1 → LMR51430XFDDCR (500 kHz FPWM);
  - R4/R5 → 47.5 k / 10.2 k 0.1 %;
  - L1 6.8 µH (SRP7050WA-6R8M);
  - C40 feed-forward left unpopulated with pads retained.
- **Supporting calculations:**
  - Inductor ripple: about 0.729 A typical at 12.6 V / 500 kHz, about 1.013 A worst case at minimum inductance and 450 kHz.
  - Raising the rail also moved the DRV8876 current-limit thresholds, so they were recalculated (section 4.4).
- **Result:** Board D measures about 3.37 V at TP6, inside the calculated window.

### 4.3 MCU, debug and test access

- STM32G071RBT6, with VDD, VDDA and VREF+ all on the 3.394 V rail.
- 18 MCU pins are deliberately left unconnected, with explicit no-connect nets.
- SWD on a 5-pin header (VTref, SWDIO, GND, SWCLK, NRST), USART2 on a 3-pin header, and a reset button.
- 32 test points cover:
  - every power net;
  - every driver PWM, DIR, nFAULT and current-sense node;
  - the encoder lines, IMU bus and IMU interrupts.
- An electrical map lists each test point's net and board coordinates for probing.

### 4.4 Motor and pump drivers

- **Drivers:** three DRV8876 in PH/EN mode. EN gets 20 kHz PWM from TIM1 and PH comes from a GPIO. The pump's PH is tied high, so the pump runs one way only.
- **Supporting parts per driver:** VCP 100 nF, CPH–CPL 22 nF, VM 100 nF placed within about 3 mm, and 15 thermal vias under the exposed pad.
- **Current limit:** VREF comes from a 10 k / 10 k divider of the 3.394 V rail, so ITRIP = VREF / (1000 µA/A × R_IPROPI).
  - Wheels: 1.697 V / 1.5 V/A = 1.131 A, just below the motor's 1.2 A stall rating.
  - Pump: 1.697 V / 2.2 V/A = 0.771 A.
- **Fault handling:** IMODE is left Hi-Z, so over-current latches the driver off. All three nSLEEP pins share PC8, so clearing a latched fault resets all three drivers at once. This was flagged as a firmware requirement.
- **Thermal (calc):** design review estimated 45–60 °C/W for this 2-layer board, which gives a 60–80 °C junction rise at the current limit. That is below the 160 °C minimum thermal shutdown. Not measured.

### 4.5 Sensor interfaces

- **ToF:**
  - Three VL53L0X share one I2C bus and all power up at the default address 0x29.
  - The firmware holds every XSHUT low, then releases one sensor at a time, checks model ID bytes EE AA 10 and assigns 0x2A, 0x2B and 0x2C.
  - XSHUT is driven open-drain (pull low or release) because the breakout has its own pull-up to its regulated rail. Driving it push-pull high was avoided.
- **IMU/magnetometer:** both sit on a local I2C1 bus whose 3.3 V rail is switched by a TPS22919 from PC12, so firmware can power-cycle a hung sensor.
- **Cliff:** an analog reflectance reading with the emitter off is subtracted from one with it on, which rejects ambient light.
- **Buttons:** active low with 10 kΩ pull-ups, 1 kΩ series and 100 nF, plus a 20 ms firmware debounce.
- **Encoders:** 4.7 kΩ pull-ups and 1 kΩ series resistors into TIM2 (32-bit counter, left) and TIM3 (16-bit counter, right) in encoder mode.

### 4.6 PCB layout and fabrication

- **Layout:**
  - 2-layer board with a GND pour on both layers.
  - 2.0 mm tracks for motor/pump power, 0.5 mm for medium current, 0.2 mm for signals.
  - 379 vias in two sizes.
- **Checks with the fabrication-time rules:**
  - DRC: 0 errors, plus 1 intentional warning (C40 library footprint).
  - ERC: 0 active issues, plus 2 justified exclusions (BMI270 SDO and MMC5983MA SPI_SDO strapped to GND).
  - Unconnected items: 0. Schematic/PCB parity: 0.
- **Fabrication outputs:**
  - 9 Gerber layers, a Gerber job file, and separate PTH and NPTH drill files.
  - A stencil package (top paste and outline).
  - A manufacturing manifest with SHA-256 hashes of each file and of the source board.
  - The PCB and stencil were made by JLCPCB.
- **Stencil review:** JLCPCB's production stencil data was compared against the submitted paste layer, aperture by aperture.
  - Registration needed translation only: no mirror, rotation or scale.
  - All 398 submitted openings appear in production. The production file has 402 regions because 2 large pads were each split in two.
  - Total opening area dropped from 539.73 to 479.19 mm², about 11.2 % less, from the fab's standard aperture rules.
  - DRV8876 lead apertures were about 33.6 % smaller, while the exposed-pad windows were unchanged.
  - The smallest area ratio at 0.10 mm thickness is about 0.814, above the 0.66 paste-release guideline.
  - Conclusion: acceptable for the prototype. Driver leads would be inspected after reflow.
- **Connector orientation catch (before assembly):** a geometric review showed the plug-entry faces of the Phoenix 5.08 mm headers (J1, J2, J7) pointed inward. J1's opening was 1.2 mm from the fuse holder, and the 26 mm plugs would hit nearby parts. All three were mounted rotated 180°, matching the outward variant in the mechanical CAD, and the terminal-to-net mapping was rechecked.
- **Project-file regression (process issue):** after the order, the KiCad project file lost its 5 netclasses, its rule set and the ERC exclusions. DRC then reported 8 hole-clearance errors against the new default 0.25 mm rule. Hashing confirmed that the copper still matched the fabricated artwork. A backup of the fab-time project file is kept.

### 4.7 Assembly and bring-up: problems, root causes and fixes

| # | Symptom | Root cause (as established) | Fix / outcome |
|---|---|---|---|
| 1 | First power-up (Board C): logic rail 1.9 V instead of about 3.39 V; FB 0.348 V, EN 1.41 V, supply drawing 3 mA | Fault in the buck's bootstrap path. Whether it was the part, the joint or the pad was not determined | Replaced bootstrap capacitor C6 → rail came up at about 3.39 V |
| 2 | Board C later: logic rail about 3 Ω to ground; short remained with U1 and L1 removed | Buck switch node (C6 pad 2) shorted to ground while probing live, which caused a spark | Board C set aside; a fresh board (Board D) was assembled in stages: input/buck first, then MCU, then drivers, then sensors |
| 3 | Board D first power: resistance checks showed no hard short | Staged gate: 12.0 V at 50 mA limit, scope on TP6 referenced to TP5 | TP6 about 3.37 V, supply in constant-voltage mode, clean startup |
| 4 | Left driver: static output stuck one way, TP21 (DIR) read 0.6 V | Solder joint fault on the left direction path (exact joint not identified) | Reflowed → outputs swapped correctly, TP21 3.3 V |
| 5 | J16 / J17 buttons not detected; J17 pin read 1.5 V | Poor solder joints on R35 (J16) and on R49 and R50 (J17) | Resoldered → J16 4 cycles, J17 3/3 presses with 6 raw edges |
| 6 | Assembly notes gave the wrong ToF bus pins | Original assembly notes named the ToF bus PB6/PB7. The netlist routes it to PB10/PB11 (I2C2) | Firmware and docs corrected to PB10/PB11; netlist made the reference |
| 7 | An early diagnostic sometimes froze at its first timer wait after power-on | Not isolated | All later programs set VTOR explicitly, confirm SysTick interrupts arrive, fall back to polling, and run IWDG. No freezes since |
| 8 | UART blank, later corrupted (spaces arrive as '0'/'8', NUL bytes) | Loose jumper wires on J4 (confirmed by the user re-seating them) | Secured wiring; logs clean afterward |
| 9 | Left wheel turns backward for "forward" | Left motor and encoder are mirrored on the chassis | Firmware sign convention: left forward = PD0 low, left encoder negated. Applied to the test program, the robot firmware defaults and the protocol spec |
| 10 | Pump current sense reads a constant 494–501 mA regardless of duty | Not confirmed. Suspect an open in the R32 / R48 / PC5 path; a floating ADC input holds the previous channel's charge | Deferred; documented as "ignore" for the robot firmware |
| 11 | Right encoder counted about 1/4 of the motion in the BACKWARD step only, while the wheel turned normally | Not confirmed. Suspect the J6 pins 5/6 encoder path or noise | Deferred; right encoder marked advisory only |
| 12 | Magnetometer stopped working | Not determined (it had earlier passed ID, init and 4,122- and 1,318-sample runs) | Marked broken; robot firmware must not initialize it |

---

## 5. Final results (hardware, Board D, 12 V bench supply, wheels raised)

### 5.1 Power and supply sense

| Measurement | Result |
|---|---|
| Logic rail TP6 to TP5 | about 3.37 V (calc nominal 3.394 V) |
| VIN read by ADC (×11 divider, VDDA taken as 3.37 V) on a 12.0 V supply | about 12.2 V (about +2 %, uncalibrated) |
| Minimum VIN during both-wheel motor sequence | 12.11 V (v1 run), 12.17 V (v2 run) |
| VIN during pump 30 / 60 / 100 % run | 12.26 V dipping to 12.14 V |

### 5.2 ToF sensors (three VL53L0X on one bus, firmware `tof_diag`)

| Test | Result |
|---|---|
| Cold boots with all three connected | 4 of 4 clean (all three initialized, unique addresses) |
| Clean continuous runs | about 1,150+ samples per sensor with 0 I2C errors |
| Hot unplug of left and center sensor during a run (t ≈ 290–311 s) | Detected; both re-initialized and recovered |
| Dropouts | Only while sensors were being handled (t ≈ 150–178 s) |
| No-target behavior | Status 4, 6 or 9 (raw 8190/8191), or occasionally status 11 with raw 0. Classified as "clear", not a fault |

### 5.3 Buttons (firmware `button_diag`, 1 ms sampling, 20 ms debounce, pass = 3 clean cycles)

| Input | Clean press/release cycles | Glitches |
|---|---|---|
| Left bumper J15 (PC2) | 5 | 0 |
| Right bumper J16 (PC3) | 4 | 0 |
| START J17 (PD9) | 3 | 0 |

### 5.4 Wheel motors (firmware `motor_sequence`, 25 % duty, 300 ms ramp, 1.5 s hold, 200 ms ramp-down, 700 ms brake)

| Step (v2, with corrected left sign) | Left counts | Right counts |
|---|---|---|
| FORWARD | +4,430 | +3,601 |
| BACKWARD | −4,450 | −962 (fault #11) |
| Spin RIGHT | +4,389 | −4,204 |
| Spin LEFT | −4,423 | +4,302 |

| Other measurement | Result |
|---|---|
| Steady speed at 25 % duty (v1 run) | about 2,600 counts/s left, 2,300–2,500 counts/s right |
| Peak IPROPI current per wheel | 275–412 mA (v1 run); right 320–378 mA (v2 run) |
| nFAULT | stayed high (no driver faults) in every run |
| Earlier single-wheel bursts | left +743 counts, right +832 counts (Board D); left +827, right +862 (Board C) |
| Counts per wheel revolution | **TBD** (not measured; the 8,384 default in the robot firmware is unverified) |

### 5.5 Pump (firmware `pump_test`, 30 / 60 / 100 % for 3 s each)

| Result | Value |
|---|---|
| Completed all three levels | Yes; pump audibly sped up with duty |
| nFAULT | 1 (no fault) |
| Pump current reading | 494–501 mA constant, **invalid** (fault #10) |
| Flow rate | **TBD** |

### 5.6 Earlier separate tests (not repeated in the current setup)

| Subsystem | Result |
|---|---|
| UART bidirectional | 8 reports, 5 PING/PONG, 0 timeouts |
| BMI270 | ID, Bosch configuration upload and readback, motion/tilt response |
| MMC5983MA | ID/OTP/init and rotation response; 4,122-sample run; later 2-minute run with 1,318 samples, 0 faults (now broken) |
| Cliff sensors (both) | Emitter off/on contrast and movement response over runs longer than 2 minutes |

---

## 6. Verification summary

| Item | Method | Kind of evidence | Status |
|---|---|---|---|
| Schematic ↔ PCB connectivity | KiCad netlist (XML) compared pad-by-pad with the native PCB: 462 pads, 0 net mismatches beyond 2 slash-escaping spellings | Design-time check | Pass |
| ERC / DRC / parity | KiCad 10 CLI with fab-time rules | Design-time check | 0 errors, 1 intentional warning, 2 justified ERC exclusions |
| Fabrication artwork identity | SHA-256 of all 12 export files vs manifest; current copper vs fab source | Design-time check | 12/12 match |
| Stencil vs submitted paste | Gerber + DXF geometry comparison, area-ratio calculation | Design-time analysis | Acceptable; −11.2 % area |
| Regulator setpoint and tolerance | Hand calculation from datasheet reference and resistor tolerance | Design-time analysis | 3.338–3.451 V window |
| Regulator output | DMM and scope on TP6 | Hardware measurement | about 3.37 V |
| Driver ITRIP, thermal estimate | Calculation | Design-time analysis | 1.131 A / 0.771 A; thermal not measured |
| Firmware logic before flashing | Each compiled image run in a CPU emulator (Unicorn) against modeled GPIO, timers, ADC, I2C, USART and watchdog, with scripted fault and button scenarios. 22 firmware folders have a checker (21 diagnostics plus the integrated app) | Model / simulation check | Pass (not a hardware test) |
| ToF ×3 | UART logs, cold boots, unplug/recovery | Hardware test | Pass |
| Buttons ×3 | UART logs | Hardware test | Pass |
| Wheels + left encoder | UART logs plus visual direction check | Hardware test | Pass (raised wheels, 25 % duty) |
| Right encoder | UART logs | Hardware test | Unreliable |
| Pump drive | UART log plus audible speed change | Hardware test | Pass |
| Pump current sense | UART log | Hardware test | Fail (deferred) |
| Magnetometer | — | Hardware test | Fail (deferred) |
| Battery power, inrush, UVLO | — | — | Not tested |
| Floor driving, thermal, stall | — | — | Not tested |

---

## 7. Tools, techniques and reference documents

**Tools**
- KiCad 10: schematic, PCB, ERC/DRC, netlist export, Gerber viewer, Python `pcbnew` API for read-only board checks.
- STM32CubeIDE 2.2.0 GNU ARM toolchain (GCC 14.3), PowerShell build scripts, STM32CubeProgrammer with ST-LINK over SWD (hot-plug RAM reads).
- Python 3.13: pyserial UART monitor with log files, Unicorn CPU emulator for compiled-image tests, scripts that parse the PCB, BOM and Gerber files.
- Bench: current-limited DC supply, DMM, oscilloscope, USB-UART adapter (FTDI), soldering iron and stencil paste.
- Fusion 360 for the chassis (v004, all PLA), Bambu slicer for printing.
- DigiKey cart with a scripted BOM audit; JLCPCB for the PCB and stencil.

**Techniques**
- Staged bring-up: power stage only, then MCU, then one driver, then sensors. Every stage gated on measured results.
- Outputs-off firmware first; actuators only with raised wheels and a current-limited supply.
- RAM status block with magic word for SWD readout when serial output is unavailable.
- Software interlocks: watchdog, fault, stall, sag and over-current stops, cooldown after a stop.
- Source-identity hashing so fabricated artwork, CAD and logs can be tied together.
- Tolerance stack-up calculation for the regulator setpoint.

**Reference documents** (datasheets and application material consulted, per project notes)
- TI LMR51430 datasheet; TI DRV8876 datasheet; TI TPS22919 datasheet.
- ST STM32G071 datasheet and pin data.
- ST VL53L0X datasheet and the Pololu VL53L0X library; Bosch BMI270 datasheet and configuration file; memsic MMC5983MA datasheet.
- Cytron SPG30E motor/encoder data; Pololu QTRX-HD-01A data; Adafruit VL53L0X breakout schematic.
- Tenergy 31012 battery datasheet and safety precautions; JLCPCB stencil aperture-processing standard.

---

## 8. Resume bullets

### PCB and hardware design
1. Designed a 140 × 80 mm, 2-layer KiCad 10 controller board (10-sheet hierarchy, 118 nets, 166 footprints, 379 vias). It hosts an STM32G071 MCU, three DRV8876 H-bridge drivers and interfaces for 7 sensors (5 of them on two I2C buses) plus 2 wheel encoders.
2. Designed 3S Li-ion power entry with a 3 A fuse, P-FET reverse-polarity protection, a 15 V TVS and about 1 mF of bulk capacitance, feeding an LMR51430 500 kHz buck converter.
3. Switched the buck regulator and 0.1 % feedback divider before fabrication after a tolerance analysis showed the original 3.296 V rail (3.161–3.435 V worst case) could not guarantee the 3.3 V encoder minimum. The new rail is 3.394 V (3.338–3.451 V); measured 3.37 V on the built board.
4. Set DRV8876 current limits from a VREF divider and IPROPI resistors: 1.131 A per wheel, just below the 1.2 A motor stall rating, and 0.771 A for the pump. Wheel current is sensed through RC filters into the MCU ADC.
5. Laid out 32 labeled test points and dedicated SWD and UART headers, and kept a coordinate-indexed probe map, which cut fault isolation down to single nets.

### Manufacturing and assembly
6. Released fabrication outputs (9 Gerber layers, PTH and NPTH drills: 494 plated and 4 non-plated holes) with a SHA-256 manifest. Audited a 53-line, three-board DigiKey BOM ($206.95 in parts).
7. Audited the fab's production stencil against the submitted paste layer, aperture by aperture: 398 → 402 regions, 11.2 % less total area, 33.6 % less on driver leads, minimum area ratio 0.814. Accepted it for the prototype with targeted post-reflow inspection.
8. Caught before assembly that three 5.08 mm power headers faced inward into the fuse and power parts. Mounted them rotated 180° after re-mapping the terminal nets.

### Bring-up, debug and test
9. Brought up the board in gated stages (power, then MCU, then drivers, then sensors) on a current-limited 12 V supply. Diagnosed a 1.9 V buck output to the bootstrap-capacitor path, and fixed solder-joint faults on a direction line and on three button filter resistors.
10. Validated three VL53L0X ToF sensors sharing one I2C bus with XSHUT address sequencing: 4/4 clean cold boots, about 1,150+ samples per sensor with 0 I2C errors, and recovery from hot unplug.
11. Verified both wheel motors and drivers through a four-step forward/back/spin sequence with encoder feedback (about 4,400 counts per 1.5 s step at 25 % duty, 275–412 mA peak per wheel, VIN ≥ 12.11 V), and fixed a mirrored left motor and encoder with a firmware sign convention.
12. Found and documented three hardware faults (pump current sense, right encoder, magnetometer) and handed the robot-firmware developer a disable/ignore list with root-cause suspicions.

### Embedded firmware
13. Wrote 23 single-purpose bare-metal C diagnostic programs for the custom board (register-level, no HAL; 5,515 lines of C) for the STM32G071: I2C, ADC, timer encoder mode, 20 kHz PWM, USART, watchdog and fault handlers.
14. Hardened startup against an intermittent post-power-on hang with explicit VTOR, a SysTick liveness check with polled fallback, a 1 s IWDG and a HardFault reporter. No hangs after the change.
15. Built software motor interlocks: stop on button, bumper, nFAULT, VIN < 10.5 V, over-current, encoder stall (< 20 counts per 400 ms) or ADC failure, then a 2 s cooldown.

### Verification methodology
16. Tested each compiled ARM image before flashing in a CPU emulator against modeled peripherals (GPIO, TIM, ADC, I2C, USART, IWDG), with scripted button, fault, sag and stall scenarios, and with a CPU-fault case, all before any hardware run.
17. Cross-checked schematic and PCB connectivity pad by pad (462 pin-to-net entries) and tied CAD, Gerbers and firmware images to logs with SHA-256 hashes.

### One-liners
- Designed, fabricated and brought up a 2-layer STM32 motor-and-sensor controller PCB for an autonomous mopping robot, validating ToF, motor, encoder, pump and input subsystems on hardware.
- Bare-metal STM32G071 bring-up: 23 register-level test programs, checked in emulation before flashing, verifying three ToF sensors and three DRV8876 drivers on a custom board.
- Caught a power-rail tolerance problem before fabrication by worst-case analysis and fixed it with a regulator and divider change; measured 3.37 V against a 3.394 V target.

---

## 9. Interview preparation

### 9.1 Questions and answers

**Q: Walk me through the board.**
A: The board has a 3S Li-ion input with a fuse, a P-FET for reverse polarity and a TVS. An LMR51430 buck makes the 3.39 V logic rail. An STM32G071 drives three DRV8876 H-bridges (two wheels, one pump) with 20 kHz PWM and reads their IPROPI current outputs on the ADC. Three VL53L0X ToF sensors share I2C2. A switched local I2C1 rail feeds the IMU and magnetometer. There are two analog cliff sensors, three buttons and two quadrature encoders. It is two layers, 140 × 80 mm, with GND poured on both sides.

**Q: Why did you change the regulator?**
A: The encoders need at least 3.3 V and share the logic rail. The original TPS54302 divider gave 3.296 V nominal, and its worst-case range went down to 3.16 V. I couldn't just raise the setpoint because the VL53L0X AVDD maximum is 3.5 V. With a 0.600 V-reference LMR51430 and 0.1 % resistors, the static window is 3.338–3.451 V, which fits both limits. I measured 3.37 V on the board.

**Q: How do three identical I2C sensors share one bus?**
A: They all boot at 0x29. I hold every XSHUT low, release one, check its model ID, write a new address (0x2A, 0x2B or 0x2C), then release the next. XSHUT is open-drain because the breakout pulls it up to its own rail.

**Q: How did you set the motor current limit?**
A: The DRV8876 trips at VREF / (A_IPROPI × R_IPROPI). VREF is half the 3.394 V rail, 1.697 V. With 1.5 kΩ and 1000 µA/A that gives 1.131 A, just under the motor's 1.2 A stall current. The pump uses 2.2 kΩ, which gives 0.771 A.

**Q: How did you test firmware without risking the board?**
A: Each image ran in a CPU emulator with modeled peripheral registers before flashing. Scripts injected button presses, nFAULT, voltage sag and stalls, and checked the UART text and pin states. Separately, code review before flashing caught a wrong GPIO reset bit for right-wheel reverse and a stop reason that was cleared too early. Then on hardware I used raised wheels, a 0.25–0.5 A supply limit, a watchdog and software interlocks.

**Q: What was the hardest bug?**
A: The first board's regulator came up at 1.9 V. Feedback was 0.348 V and enable was valid, so the divider and enable weren't the problem. That pointed at the switching/bootstrap path, and replacing C6 fixed it. Later I shorted that board's switch node while probing it live and damaged it. That taught me to probe only with power off or on a known-safe node, and I built Board D in gated stages.

**Q: What's still wrong with it?**
A: Three things, all documented:
- Pump current sense reads a constant value. I suspect an open in the R32/R48/PC5 path.
- The right encoder undercounts in one direction. I suspect the connector or harness.
- The magnetometer is dead.

None of them blocks driving. The robot firmware ignores all three.

**Q: Why no hardware E-stop?**
A: A separate arm/E-stop sheet was drafted but not instantiated, to keep the prototype simple. Safety relies on the main power switch, the shared driver sleep line, a watchdog, and firmware stops on bumpers, faults and supply sag. A design review flagged this, and a hardware break input on TIM1 is a next-revision item.

### 9.2 Design decisions and alternatives

| Decision | Chosen | Alternatives considered | Reason |
|---|---|---|---|
| Logic regulator | LMR51430 buck, 0.1 % divider | Keep TPS54302 with a new divider; separate rails for encoders and ToF | Only option that met the encoder minimum and the ToF maximum without changing the supply architecture |
| Motor driver mode | DRV8876 PH/EN | PWM-on-both-inputs (IN/IN) | One PWM timer channel per motor; direction on a plain GPIO |
| Driver sleep | One shared nSLEEP (PC8) | Separate nSLEEP per driver | Saves pins and gives a single "all actuators off" line; cost is that clearing one fault resets all three |
| ToF addressing | XSHUT sequencing | I2C mux; separate buses | No extra parts; three GPIOs |
| IMU power | Load switch (TPS22919) | Always on | Lets firmware power-cycle a hung sensor bus |
| Firmware style for bring-up | One small register-level program per subsystem | Single integrated app; vendor HAL | Isolates faults; tiny images; behavior fully visible in registers |
| Test harness | Emulated compiled image | Unit tests on host only | Tests the actual binary, including startup and interrupts |

### 9.3 Lessons learned

- Do a worst-case tolerance stack on shared rails early. Nominal values hid an encoder supply problem.
- Check connector plug-entry direction and mating-plug envelopes in 3D before ordering.
- Never probe a buck switch node live with a ground clip nearby. Gate every power-up with resistance checks and a low current limit.
- Verify pin assignments against the netlist, not hand-written notes (the PB6/PB7 vs PB10/PB11 error).
- A RAM status block with a magic word makes the board debuggable even when the UART is dead.
- Loose jumper wires create convincing "firmware" bugs. Secure the harness before changing code.
- Keep project rule files under version control. A settings regression produced 8 false DRC errors.

### 9.4 Next steps and test plan

1. Measure counts per wheel revolution and wheel diameter.
2. Diagnose the right encoder: scope J6 pins 5/6 and TP40/TP41 while driving backward, and check continuity of the harness.
3. Check the pump current-sense path (R32, R48, PC5) for continuity, then compare TP45 against TP46 with the pump running.
4. Retest the BMI270 and cliff sensors in the current setup.
5. Run a battery test once a known-good pack is available: inrush, startup at partial charge against the 10.45 V UVLO, and sag under combined load.
6. Thermal check of DRV8876 under sustained load; stall-current behavior.
7. Integrated firmware on raised wheels, then supervised floor runs.

---

## 10. Scope limits and compromises

- All results are from a 12 V bench supply with raised wheels. No battery, floor or full-load operation has been done.
- The buck UVLO (10.45 V on, 9.20 V off typical; up to 11.8 / 10.6 V worst case) is high for a 10.8 V nominal pack. Design review recommended a different R7, but the board was built with the original values. Battery startup margin is untested.
- No hardware E-stop. Safety stops are in firmware.
- The ADC reference is taken as the measured rail (3.37 V), not calibrated. VIN reads about +2 %.
- Wheel current-sense values are plausible but uncalibrated.
- Inrush into about 1 mF bulk capacitance is unmeasured.
- Driver thermal performance, stall behavior, I2C rise times and EMI are unmeasured.
- Board-side model checks run the real binary against modeled peripherals. They prove logic, not hardware.
- Accepted prototype compromises: clipped silkscreen in places, the U5 thermal copper as laid out, and the C20 bypass routing detour (estimated 10–15 nH, judged negligible).
- Robot-level firmware (autonomy, dashboard integration) belongs to a teammate. An earlier integrated firmware and local dashboard exist in the repository but have not been run on the robot.

---

## 11. File locations (repository root: `Mopbot/`)

| Item | Path |
|---|---|
| Schematic root and sheets | `PCB/main_stm_board/main_stm_board.kicad_sch`, `01_…` to `10_…kicad_sch` |
| PCB layout | `PCB/main_stm_board/main_stm_board.kicad_pcb` |
| Fab-time project backup | `PCB/main_stm_board/_restore_backup_2026-10-12T23-13-16-756/` |
| Gerbers, drills, manifest, fab and stencil ZIPs | `PCB/gerber_files/main_stm_board/` |
| Interactive BOM | `PCB/main_stm_board/bom/ibom.html` |
| Ordered BOM / cart audit | `procurement/2026-10-12-three-boards/` |
| Design review (20 Oct) | `PCB/reviews/2026-10-20_main_board_review/` |
| Stencil review | `docs/manufacturing/2026-10-15_stencil_review/` |
| Electrical map (pins, nets, test-point XY) | `docs/Mopbot_Electrical_Map_2026-11-30.md` |
| Running engineering log | `docs/Mopbot_Running_Handoff.md` |
| Bring-up probe tables | `docs/Mopbot_Board_Bringup_Handoff_2026-11-02.md` |
| Notes for robot firmware | `docs/Mopbot_Board_Notes_For_Robot_Firmware_2026-12-01.md` |
| Diagnostic firmware (23 board programs, plus `motor_encoder_bench` for an earlier Nucleo/L298N bench) | `firmware/<name>/` (`main.c`, `build.ps1`, `check_image.py`, `README.md`, `build/`, `logs/`) |
| Key test logs | `firmware/tof_diag/logs/`, `firmware/button_diag/logs/buttons_2026-12-01_182240.log`, `firmware/motor_sequence/logs/motors_2026-12-01_183843.log`, `firmware/pump_test/logs/pump_2026-12-01_185040.log` |
| Integrated firmware / dashboard (not run on robot) | `firmware/mopbot_app/`, `desktop/mopbot_dashboard/`, `protocol/spec.json` |
| Mechanical CAD | `mechanical/fusion/2026-11-12_v004_PLA_bumper/` |
