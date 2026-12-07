# Mopbot main PCB: independent engineering review

**Date:** 20 Oct 2026 (v2: updated the same evening after access to the full `Mopbot/` folder)
**Board:** `main_stm_board`, 140 × 80 mm, 2 layers, 1.6 mm, 1 oz
**Scope:** the as-ordered copper artwork, the current schematic, the purchased parts (DigiKey three-board cart), JLC's processed stencil, the Fusion v002 notes, the bench results and the handoffs. Each was reviewed against manufacturer documentation. No CAD, firmware, fabrication or stencil files were changed.

> **v2 changes:**
> - **Withdrew** the v1 suggestion to lower the rail to 3.31 V. The Cytron SPG30E encoders need ≥ 3.3 V, so the 3.39 V setpoint is useful headroom.
> - **Added** an R7 fix that uses only parts already in the cart.
> - **Expanded** the inrush item to cover the pack's protection board and the purchased DMP3010LK3.
> - **Closed** the EXTI and mounting-hole items using the selected modules and hardware.
> - **Confirmed** the stencil numbers independently.

---

## 1. Bottom line

**I found no electrical defect that requires a trace cut, jumper wire or respin.** The schematic, netlist and copper agree. Every MCU pin function checks out against ST's pin data. Every IC pinout and land pattern I could check against a package drawing is correct: LMR51430, DRV8876, BMI270, MMC5983MA, TPS22919, the STM32G071 LQFP64, and both DMP3007LK3 and the purchased DMP3010LK3.

**Before soldering the affected parts:**

1. **Mount J1, J2 and J7 rotated 180°.** As placed, their plug-entry faces point inward. J1's opening is 1.2 mm from the F1 fuse holder, and the 26 mm Phoenix 1792249 plugs would also run into Q1, D1, C4, R1 and TP1 to TP3. Rotated, all three clear every neighbour. This matches the outward variant you already approved in the Fusion v002 model. The terminal-to-net mapping is in §4.1.
2. **Change the buck enable (UVLO) divider.** With R7 = 13.3 kΩ, the 3.3 V buck starts at **10.45 V typical, up to 11.8 V worst case**. That is 3.48 to 3.93 V per cell on your Tenergy 31012. It stops at **9.20 V typical, up to 10.6 V**. A worst-case regulator part would refuse to boot on a pack around 60–70 % charged, and could brown out the MCU during motor starts.
   - **Best:** R7 = 18.0 kΩ 1 % 0805. It isn't in the cart (for example Yageo RC0805FR-0718KL, about $0.10).
   - **With parts on hand:** replace R7 with a 10 kΩ, and stack a second 100 kΩ directly on top of R6, making about 50 kΩ. That gives 7.36 V on and 6.48 V off (typical).

   Keep 13.3 kΩ only if the high cutoff was deliberate.

**Before any further CAD work:** restore the fab-time `.kicad_pro` from `_restore_backup_2026-10-12T23-13-16-756/`. The current project file (saved 20 Oct, 09:16) has lost all five netclasses, the netclass patterns, the 0.2 mm rule set and the two justified ERC exclusions. The ordered boards are unaffected.

**Test first:** switch-on inrush into about 1 mF of bulk capacitance. This is the one remaining item that could stop the robot from powering up reliably. The pack's protection PCB may trip on it, the 3 A fuse may fatigue, and the DMP3010's body diode takes the initial pulse (§4.9).

Everything else falls into one of three groups: an operating limit, a firmware requirement (most already listed in your firmware handoff), or a measurement only hardware can settle.

![Overview](images/01_overview_annotated.png)
*Figure 1. As-ordered top side with the numbered findings. Red: J1/J2 plug paths as placed. Green arrows: recommended mounting direction.*

---

## 2. What was reviewed

### 2.1 Revision identity

| Item | Evidence | Result |
|---|---|---|
| Fab ZIP `Mopbot_Main_Fab_2026-10-11.zip` | SHA-256 `7e27fea3…bc03d9`; all 12 members match `manufacturing_manifest.json` | Intact |
| Manifest source board | `e87bf44b…05302a8`, 2,213,902 B | = `_restore_backup_…/main_stm_board.kicad_pcb` |
| Current `main_stm_board.kicad_pcb` | `c9208817…3f88e` | Differs from the fab source **only** in three plot-dialog settings (`sketchdnponfab`, `crossoutdnponfab`, output directory). Copper, footprints, zones and fills are identical. This resolves the open "reason not determined" note in the running handoff (12 Oct). |
| Schematics (10 files) | Current vs `_restore_backup_` | Byte-identical |
| Stencil ZIP `F_Paste` | Same hash as the fab ZIP member | Consistent |
| `.kicad_pro` | Current vs fab-time | **Regressed** (F8) |

Current CAD copper equals the fabrication package. The handoff records the order as user-reported. I treated the fab ZIP as the manufactured artwork, without a JLC order record. Full hashes are in `evidence/hashes.txt`.

### 2.2 Automated checks (KiCad 10.0.7 CLI)

| Check | Fab-time project rules | Current `.kicad_pro` |
|---|---|---|
| ERC | 0 active; 2 justified exclusions (BMI270 SDO and MMC5983MA SPI_SDO strapped to GND against a PWR_FLAG) | Same 2 now active, because the exclusions were lost |
| DRC | 0 errors; 1 intentional warning (C40) | 8 hole-clearance errors (pour 0.2005 mm from the NPTH holes vs the new 0.25 mm default) |
| Unconnected / parity | 0 / 0 | 0 / 0 |
| Zone refill then DRC | Unchanged | n/a |

### 2.3 Other inputs used in v2

- `procurement/2026-10-12-three-boards/`: the cart CSV, quantity plan and cart review. These establish the **purchased** values. Q1 was bought as **DMP3010LK3-13**, not the DMP3007LK3 in the schematic. R4/R5 are Yageo 0.1 %. The cart has 13.3 kΩ for R7 and **no 18 kΩ or 10.5 kΩ**. It also has nylon standoffs and washers, Phoenix **1792249** plugs, and unpolarized Harwin M20 housings for J5/J6.
- `docs/Mopbot_Running_Handoff.md`, Appendices H–T. These give the selected modules:
  - motors: Cytron SPG30E-GR131, 0.4 A rated, 1.2 A stall, encoder 3.3–5 V
  - battery: Tenergy 31012 protected 3S1P, 4 A continuous
  - ToF: Adafruit 3317, VIN 3–5 V
  - cliff: Pololu 4401 analog, 2.9–5.5 V
  - main switch: Carling V1D1S00B (20 A DC)
  - bumper and start: NKK GB215AP
- `docs/Mopbot_Firmware_Handoff.md`: pin map and planned startup sequence, compared below.
- `docs/Mopbot_CAD_Handoff.md`: v002 notes. The Phoenix outward variant was approved and no F1 or plug clash appears in 17b.
- `docs/manufacturing/2026-10-15_stencil_review/`: review plus JLC production `GBX`. I independently re-rendered it (§4.13).
- `firmware/motor_encoder_bench/`: Nucleo/L298N bench method and results.

---

## 3. Prioritized findings

Severity: **High** = blocks use or risks damage. **Med** = likely malfunction or confusing failure. **Low** = margin or robustness. Status: **Confirmed**, **Credible risk**, or **Measurement-dependent**.

| # | Finding | Sev. | Status | In ordered artwork? | Action | Fix on these boards |
|---|---|---|---|---|---|---|
| F1 | J1/J2 plug paths blocked by F1, Q1, D1, C4, R1 and TP1–3; J7 plug lands over R26–R33 | **High** | Confirmed (geometry; the CAD agrees) | Yes | **Fix before assembly** | Mount J1, J2 and J7 rotated 180°; mapping in §4.1 |
| F2 | Buck UVLO is 10.45 V on / 9.20 V off (worst case 11.8 / 10.6 V) on a 10.8 V-nominal pack | **Med–High** | Confirmed calculation | Yes (R6/R7) | **Change before assembly** | R7 → 18.0 kΩ, or R7 → 10 kΩ with 100 kΩ stacked on R6 |
| F9 | Switch-on inrush into about 1 mF: risk of pack protection trip, fuse fatigue, Q1 body-diode pulse | **Med** | Measurement-dependent | Yes | **Test first** | Bench and pack test; mitigations in §4.9 |
| F4 | Current limits 1.13 A (wheels, about the 1.2 A motor stall) and 0.77 A (pump); thermal, VM-trace and fuse envelope | Med | Confirmed values | Yes | **Operating limit** | Keep R18/R25 ≥ 1.5 kΩ; firmware stall cut-off |
| F5 | Overcurrent latches off (IMODE Hi-Z); one shared nSLEEP clears all drivers | Med | Confirmed; already in the firmware handoff | Yes | Firmware | Recovery routine with retry limit |
| F6 | No hardware stop: debug halt, hard fault or hung loop can leave PWM running | Med | Credible risk | Yes | Firmware before the first motor test | DBG_TIM1_STOP, IWDG; **new:** PD9 as TIM1_BKIN2 |
| F7 | J5/J6 are unkeyed, mirror-image 0.1" headers with unpolarized Harwin M20 housings carrying motor drive and encoder lines | Med | Credible handling risk | Yes | Fix before first motor connection | Mark pin 1 on board and cable; continuity check |
| F8 | Current `.kicad_pro` lost netclasses, rules and ERC exclusions | Med (process) | Confirmed | **No** (CAD only) | Before next CAD edit | Restore the fab-time `.kicad_pro` |
| F3 | Rail = 3.394 V (3.338–3.451 V). Encoder minimum is 3.3 V, leaving ~38 mV worst-case margin before distribution drop | Low–Med | Confirmed calculation; drop needs measurement | Yes | Measure at J5-4/J6-4 | **Do not** lower the rail |
| F10 | Q1 is the purchased DMP3010LK3 (NRND, no gate ESD diode), not the DMP3007LK3 in the CAD | Low | Confirmed | Assembly choice | Note in the build record | ESD handling; ratings OK (§5.1) |
| F11 | Magnetometer 18.5 mm from the nearest high-current copper | Low | Measurement-dependent | Yes | Characterize | Calibration / sampling policy |
| F12 | Pump flow direction fixed in hardware (PH tied high); J7 wiring sets the direction | Low | Confirmed | Yes | Label at assembly | Swap the pump leads if it runs backwards |
| F13 | GND thermal-relief spokes are 0.2 mm on J1-2 and other power pads | Low | Confirmed; adequate at 3 A | Yes | Monitor | None |
| F14 | DRV8876 lead paste is 34 % below submitted (JLC processing) on already-short KiCad pads | Low | Confirmed (independent render) | Stencil | Inspect after reflow | Touch up driver leads with flux and iron |
| F15 | Buck input 10 µF ceramics are 7–12 mm from U1 | Low | Credible | Yes | Monitor | Scope SW/VIN |
| F16 | Back-powering paths: debugger 3.3 V, and the UART adapter with the board off | Low | Confirmed mechanism | Yes | Operating rule | Power the board first; never from the debugger |
| — | EXTI 2/3 sharing (v1 F14) | — | **Closed:** cliff sensors are analog ADC inputs | | | |
| — | Mounting-hole GND copper (v1 F17) | — | **Closed:** nylon standoffs and washers were purchased | | | |
| — | ToF / cliff supply range (v1 F10) | — | **Closed:** Adafruit 3317 is 3–5 V and Pololu 4401 is 2.9–5.5 V, both fine at 3.39 V | | | |

---

## 4. Detailed findings

### 4.1 F1: Phoenix headers face inward into other parts (High, confirmed)

**Where:** J1 (`BATTERY_IN`) at (71.22, 60.05), J2 (`MAIN_SWITCH`) at (71.22, 73.55), J7 (`PUMP`) at (177.96, 53.72). The footprint is Phoenix MSTBA 2,5/2-G-5,08 (1757242). The mating plug is the purchased **1792249**, 26.03 × 10.16 × 12.52 mm in catalog axes.

**Evidence:**

- J1's body spans x = 69.22–81.22 mm, and its plug-entry face is at x = 81.22, pointing into the board.
- F1's body starts at x = 82.45, which is 1.23 mm away. It overlaps 7 mm of J1's 12 mm opening width.
- With a 15 mm plug envelope (the real plug is 26 mm):
  - J1's plug path intersects F1, Q1 and D1.
  - J2's plug path intersects Q1, C4, R1, TP1, TP2 and TP3.
  - J7's plug path covers R26, R27, R28, R30 and R33.
- The running handoff (12 Oct) and the CAD handoff (checkpoint 09: "inward configuration remains invalid against F1") reached the same conclusion.

**Fix:** insert J1, J2 and J7 rotated 180° in the same holes. The two-pin pattern is symmetric. Courtyard check of the rotated bodies:

- **J1 and J2:** x 61.2–73.2 mm, no collisions. The faces are 1.25 mm inside the left edge.
- **J7:** y 43.7–55.7 mm, no collisions. The face is 3.75 mm inside the top edge, clear of H2.

The Fusion v002 outward variant (checkpoint 16/17b) shows no F1 or plug clash. Whichever way the 1792249 cable exits, it must fit the removable Phoenix/F1 wall panel.

**Terminal-to-net mapping.** A terminal carries the net of the hole it sits in.

| Header | Hole (PCB mm) | Net | As placed: seen from board interior | Rotated: seen from outside the edge, top side up |
|---|---|---|---|---|
| J1 | (71.22, 60.05), pin 1 | `VBAT_RAW` (**battery +**, to F1) | left | **right** |
| J1 | (71.22, 54.97), pin 2 | `GND` (**battery −**) | right | **left** |
| J2 | (71.22, 73.55), pin 1 | `VBAT_FUSED` (Carling terminal 2) | left | right |
| J2 | (71.22, 68.47), pin 2 | `VBAT_SWITCHED` (Carling terminal 3) | right | left |
| J7 | (177.96, 53.72), pin 1 | `PUMP_OUT1` (**+ when running**) | left | **right** |
| J7 | (183.04, 53.72), pin 2 | `PUMP_OUT2` | right | **left** |

The "+"/"−" silk at J1 marks the holes and stays valid. A reversed pack on J1 is blocked by Q1 (§5.1).

**Verification:**

1. Dry-fit each header with its 1792249 plug before soldering. Check that it fully latches, touches nothing, and that the cable exits into the CAD's service envelope.
2. After soldering, check continuity from each screw terminal to TP1 (`VBAT_RAW`), TP5 (`GND`) and TP3 (`VBAT_SWITCHED`). Label every cable.

![Power entry](images/02_power_entry_detail.png)
*Figure 2. Power entry. Red: J1/J2 plug paths as placed. Purple: R6/R7 (F2). Blue: R4/R5 (F3).*

### 4.2 F2: Buck enable thresholds are high and widely spread (Med–High)

**Where:** R6 (100 kΩ, `VBAT_PROTECTED` → EN) at (79, 79) and R7 (13.3 kΩ, EN → GND) at (75, 79).

**Evidence:** the LMR51430 datasheet (SLUSE95, §7.5) gives EN rising at 1.10 / 1.227 / 1.36 V and falling at 0.95 / 1.08 / 1.22 V. Including 1 % resistors:

| Divider | ON (min / typ / max) | OFF (min / typ / max) | Per cell, typ on / off |
|---|---|---|---|
| **100 k / 13.3 k (as designed and purchased)** | 9.21 / **10.45** / **11.79 V** | 7.95 / **9.20** / **10.58 V** | 3.48 / 3.07 V |
| **100 k / 18.0 k (recommended, needs ordering)** | 7.09 / **8.04** / 9.07 V | 6.12 / **7.08** / 8.13 V | 2.68 / 2.36 V |
| **50 k (2 × 100 k stacked) / 10 k (on-hand parts)** | 6.49 / **7.36** / 8.30 V | 5.61 / **6.48** / 7.44 V | 2.45 / 2.16 V |

**Failure mode:** the Tenergy 31012 is 10.8 V nominal (3.6 V cells) and rests near 11.1 V at mid charge.

- A worst-case U1 needs 11.8 V (3.93 V per cell) just to start, so the robot can appear dead on a half-charged pack.
- During a run, motor-start sag through pack, BMS, fuse, switch and wiring can cross the 9.2–10.6 V turn-off point. The MCU then resets and the drivers sleep, which drops the load and restores the voltage. The result is a reboot loop or an unexplained stop partway through the 20-minute demo.

**Fix:** use one of the lower dividers.

- Both still keep the regulator off below about 5.6–6.1 V, above the LMR51430 VIN minimum (4.5 V) and DRV8876 UVLO (4.45 V).
- Neither is battery protection. That job belongs to the pack's protection PCB and to the firmware `LOW_BATTERY` state using `BATTERY_SENSE` (for example, stop motors and pump below about 9.9 V under load, i.e. 3.3 V per cell).
- The stacked-100 k option relies on that firmware cutoff more heavily, because its turn-off point is below a safe cell voltage.

**Verification:**

1. Put 100 mA current-limited bench power on J1.
2. Ramp up from 5 V and record where TP6 appears.
3. Ramp down and record where it disappears.
4. Compare with the table row for your divider.

Stop if TP6 chatters at a fixed input voltage.

### 4.3 F3: The rail is 3.39 V. Keep it, but measure the encoder supply (Low–Med)

**Evidence:** LMR51430 V_FB is 0.600 V ±1.5 %. With R4/R5 = 47.5 k / 10.2 k (Yageo 0.1 %, purchased), V_OUT = **3.394 V nominal, 3.338–3.451 V**.

**Effect on connected devices:**

| Device | Limit | Status |
|---|---|---|
| STM32G071, BMI270 | 3.6 V max | OK |
| MMC5983MA | Operating max and absolute max both 3.6 V | 150 mV margin; OK |
| Adafruit 3317 (VIN 3–5 V) | — | OK |
| Pololu 4401 (2.9–5.5 V) | — | OK |
| **Cytron SPG30E encoder** | **3.3 V minimum** | Worst-case static low corner leaves only **38 mV**, before ripple and the drop along the long 0.5 mm `+3.3V` route to J5/J6. The handoff estimates about 28 mV at 100 mA over the left path. |

The bench test ran the encoder at the Nucleo's 3.3 V and it worked, which is encouraging but not a guarantee.

**Action:**

- **Do not** reduce the rail (this reverses v1).
- Measure J5-4 and J6-4 against J5-3/J6-3 with motors, ToF and pump running. Expect at least 3.32 V.
- If it falls short, the cheapest fix is a short, fat supplemental wire from TP6 (+3.3V) to J5-4/J6-4 on the bottom side. That is an added parallel feed, with no trace cut.

**Firmware:** ADC full scale is VDD (3.39 V), and DRV8876 VREF is 1.697 V. Use VREFINT calibration, not a hard-coded 3.3 V. Your firmware handoff already says this.

### 4.4 F4: Current-limit, thermal and fuse envelope (Med)

**Set values** (DRV8876 Eq. 3, 1000 µA/A ±4 %):

- Wheels: **1.13 A**, at the SPG30E's published 1.2 A stall current (0.4 A rated).
- Pump: **0.77 A**, 2.5–3.9× the Adafruit 1150's 200–300 mA running current.
- ADC gain: 1.5 V/A (wheels) and 2.2 V/A (pump). The reading is valid through brake-decay PWM, because IPROPI mirrors the low-side FETs.

So wheel current regulation only engages near stall, and normal running at 0.4 A dissipates about 0.15 W per driver.

**At a sustained stall (≈1.13 A):**

- Driver conduction loss is about 0.9 W cold to 1.3 W hot.
- Estimated 45–60 °C/W on this 2-layer board (15 thermal vias into the bottom plane, Figure 4) gives a junction rise of 60–80 °C. That is warm but below TSD at 160 °C minimum.
- **Do not lower R18/R25 below 1.5 kΩ.** At 1.5 A the dissipation is about 2.4 W, and TSD becomes likely. The VM fan-out (0.25 mm × 2–3 mm) and single 0.4 mm via per motor output are also sized for this level.

**Fuse:** Littelfuse rates the 3 A MINI for **2.5 A usable continuous at 20 °C (2.2 A at 60 °C)**, per the 297 datasheet as cited in your handoff. Both wheels stalled plus the pump running is about 2.6–3.0 A, so the fuse could eventually open. That is acceptable as last-resort protection.

**Firmware:** stop a wheel when IPROPI ≥ about 1.0 A for more than 1 s while encoder counts stay near zero. Your handoff's bounded stall detection already covers this.

**Verification:**

1. Stall each wheel for ≤ 2 s at 12 V. IPROPI (TP27/TP34) should clamp near 1.70 V, with chopping visible.
2. After a 30 s stall, the driver case should be below 85 °C.
3. Measure pump start current at TP45: V / 2.2 kΩ × 1000.

### 4.5 F5: The overcurrent latch shares one nSLEEP (Med; already in the firmware plan)

IMODE is floating, so the drivers use fixed off-time chopping and **latch off on overcurrent**. Clearing a fault needs nSLEEP low or VM removed, and all three drivers share PC8. Pin 7 sits between IPROPI and OUT1 with no GND nearby, so strapping it isn't practical on these boards.

**Firmware:**

1. On any nFAULT, set all PWM to 0.
2. Take PC8 low for at least 1 ms, then high.
3. Wait at least 1 ms (t_WAKE).
4. Re-enable.
5. Cap retries at 3 per minute.

Poll the fault levels at boot, because a fault that is already low gives no edge to catch.

### 4.6 F6: Unintended-motion paths (Med, credible risk)

**Already good in hardware:** reset and brownout leave the pins Hi-Z. PC8 has 3 × 10 kΩ pull-downs plus each driver's internal 100 kΩ, and all PWM/DIR pins have 10 kΩ pull-downs. Your handoff already plans timer freeze during debug.

**Remaining paths:**

- **Debugger halt:** set DBG_TIM1_STOP with OSSI/OIS idle-low. For advanced timers, stopping the counter in debug disables the outputs as if MOE were reset; check the wording in your RM0444 revision.
- **Hard fault or hung loop:** enable the IWDG.
- **New idea, no rework:** START/PAUSE is on **PD9, which is TIM1_BKIN2 (AF2)** per ST's pin data. Enable BKIN2 active-low and pressing the NKK start button cuts both wheels and the pump in hardware, independent of the main loop. Firmware re-arms MOE after release.

### 4.7 F7: The encoder headers can be plugged in reversed (Med)

J5 has pin 1 at its right end and J6 has pin 1 at its left end. Both are unkeyed, and the purchased Harwin M20-1060600 housings are unpolarized.

If a cable goes on reversed:

- The 12 V PWM drive lands on the encoder A/B outputs.
- The encoder supply is reversed (+3.3V lands on its GND).

**Fix:** put a paint or silk mark on J5-1/J6-1 (OUT1, red wire) and on the matching housing cavity. Before first power, check continuity from the motor's red/black wires to J5-1/J5-2. A drop of hot glue or a printed key on the housing also works.

### 4.8 F8: The project file regressed after the order (Med, process)

The current `.kicad_pro` has:

- lost netclasses `ActuatorPower` (1.0 mm), `BatteryPower` (2.0 mm), `BuckSwitch`, `Ground` and `LogicPower`, plus all netclass patterns
- defaulted the clearance and hole-clearance rules
- lost the predefined track and via sizes
- lost both ERC exclusions
- reverted `used_designators` to an older count

**Fix:** keep a copy of the current file, copy the backup `.kicad_pro` over it, then re-run ERC and DRC. Expect 0 / 0 plus the C40 warning. Also change `fp-lib-table` from its absolute `C:/Users/jassu/...` path to `${KIPRJMOD}/../libraries/...`.

### 4.9 F9: Switch-on inrush (Med, measurement-dependent)

**Bulk capacitance:** C2 470 µF + C21/C27 2 × 220 µF + C32 100 µF, plus ceramics, is about 1.03 mF. Closing the Carling switch charges it through the pack (cells plus protection PCB), the 3 A fuse, the switch, wiring, and Q1's body diode. Q1's channel enhances only after about 10 kΩ × 6.2 nF Ciss, roughly 60 µs plus the Miller plateau.

| Total loop R | Peak | Time constant | I²t |
|---|---|---|---|
| 0.25 Ω (realistic guess) | ~50 A | 260 µs | 0.32 A²s |
| 0.1 Ω | 126 A | 100 µs | 0.80 A²s |
| 0.05 Ω | 252 A | 50 µs | 1.60 A²s |

**Three things to watch:**

1. **Pack protection.** Small 3S protection boards often have short-circuit thresholds in the tens of amps with sub-millisecond delays. A trip looks like "switch on, nothing happens", and may need the charger or a load removal to reset. Tenergy doesn't publish the 31012's threshold.
2. **Fuse fatigue.** Compare these I²t values with the 0297003's melting I²t in Littelfuse's 297 datasheet.
3. **Q1 (DMP3010LK3).** IDM is 100 A for 10 µs, and continuous body-diode current is 5.5 A. No longer-pulse diode rating is given. A ~50 A, ~100 µs diode pulse is very likely survivable for a DPAK, but it is unrated.

**Test:**

1. With the real pack, fuse and switch, cycle 20 times with 5 s between cycles. Every attempt must boot.
2. The fuse must stay intact.
3. Q1 must not warm noticeably.
4. If you have a current probe or a scope across a small known shunt, capture the peak.

**If the pack trips or the fuse degrades:**

- **(a)** First try leaving C2 (470 µF) unpopulated. That removes about 45 % of the charge. C21/C27/C32 still sit at the drivers, and D2 still clamps.
- **(b)** Otherwise, add an NTC inrush limiter in the battery lead, for example about 5 Ω cold and rated for ≥ 3 A steady. It drops a little voltage when hot. Its in-line placement should be re-checked against the CAD's harness envelope.

### 4.10 F10: Q1 substitution (Low, confirmed)

The cart and running handoff (12 Oct) record **DMP3010LK3-13** as the purchased Q1.

| Parameter | DMP3010LK3 (DS35716 Rev 7-3) | Board requirement |
|---|---|---|
| Pinout | G / D-tab / S | Same as DMP3007; matches footprint pads 1/2/3 |
| V_DS | −30 V | OK (D2 clamps at about 24.4 V) |
| V_GS | **±20 V** | D1 BZT52C12 (11.4–12.7 V) clamps; OK |
| R_DS(on) | 8 mΩ at −10 V, 10.2 mΩ at −4.5 V | About 0.1 W at 3 A; OK |
| Notes | **NRND**; no integrated gate ESD diode (the DMP3007 has one) | Handle with ESD precautions |

This is fine for the prototype. Record the substitution in the build notes, because the CAD BOM still says DMP3007LK3.

### 4.11 F11: Magnetometer (Low)

U3 sits 18.5 mm from the nearest high-current copper (`VBAT_PROTECTED`) and 24–34 mm from the motor outputs. Nothing runs under or opposite it. A worst-case isolated 1.13 A trace gives about 12 µT, a large fraction of the roughly 20 µT horizontal Earth field. The motors' own magnets and the steel Cytron brackets will dominate anyway.

**Action:** calibrate on the assembled robot, then compare heading with motors and pump off and on. If it shifts, sample with the motors coasted or weight yaw toward the gyro. The footprint orients the package 90° from MEMSIC's drawing, though the pin sequence is correct, so map the axes in firmware.

### 4.12 Remaining Low items

- **F12, pump direction:** U7 PH is tied high, so OUT1 is high when EN is high. Adafruit says reversing the leads reverses the flow. Wire the pump "+" to J7 pin 1 (§4.1) and check the flow direction on first run.
- **F13, 0.2 mm spokes:** J1-2 has 4 spokes per layer, 8 in total (Figure 3). They are adequate at the 3 A fuse rating. After a full-load run, check J1-2 for warmth.
- **F15, buck input loop:** C5 (100 nF) is about 3 mm from U1, while C4/C45 are 7–12 mm away. Scope the SW node and VIN; no rework unless ringing exceeds about 20 V.
- **F16, back-powering:** 3.3 V applied at J3-1 with the pack off back-feeds through L1 and the LMR51430's high-side body diode into `VBAT_PROTECTED`. Never power the board from the debugger. Connect the USB-UART after power-up (J4 has no VCC pin).
- **ToF I²C:** 2.2 kΩ on the board in parallel with each Adafruit module's 10 kΩ gives about 1.3 kΩ. Start at 100 kHz (already planned). The Adafruit SHDN and GPIO pins are in the 2.8 V domain, so keep XSHUT open-drain (already planned).
- **Cliff analog:** the board's 100 kΩ pull-up (R53/R54) sits in parallel with the Pololu 4401's own load resistor and shifts the reading. That's fine; calibrate as installed. CTRL is driven straight from PC0/PC1, which is OK as a logic input.

### 4.13 F14: Stencil and driver joints (Low, independently confirmed)

I rendered JLC's production `SO12610130002.GBX`, registered with the earlier review's (+122.319, −82.562) mm translation, alongside the submitted `F_Paste`, both at 1000 dpi:

| Region | Submitted | Production | Change |
|---|---|---|---|
| Total paste area | 541 mm² | 477 mm² | −12 % |
| U5 / U6 / U7 leads | 7.43 mm² each | 4.86–4.91 mm² | **−34 to −35 %** |
| U2 region | 31.0 mm² | 23.8 mm² | −23 % |
| C40 | 0 | 0 | Unchanged |
| Driver EP windows | — | — | Present and essentially unchanged |

This agrees with the 15 Oct review (539.7 → 479.2 mm²; leads −33.6 %), so I agree the stencil is usable.

The one compounding effect is on the drivers. KiCad's stock HTSSOP-16 pads are already short (1.05 mm, versus TI's 1.5 mm example), and JLC's change gives about 0.31 mm² × 0.10 mm of paste per lead. Expect lean driver-lead fillets.

**After reflow:**

1. Inspect every U5–U7 lead with a loupe.
2. Reflow any lead without a visible heel fillet using flux and a fine iron. Gull-wing leads make this easy.
3. Check pin-to-pin continuity for opens: OUT1/OUT2 to J5/J6/J7, and VM to TP2.

---

## 5. Circuits checked and found consistent

### 5.1 Power entry

The path is J1-1 → F1 (3 A MINI, Keystone 3568) → J2 (Carling, 20 A DC) → Q1 drain/tab → Q1 source = `VBAT_PROTECTED`.

- **Gate:** pulled to GND by R1 (10 kΩ) and clamped by D1 (cathode on source). With the pack reversed, the body diode is reverse-biased and V_GS ≈ +0.7 V, so Q1 stays off and no current flows.
- **TVS:** D2 SMBJ15A is unidirectional, cathode on the bus. Its about 24.4 V clamp is below DRV8876 VM (40 V absolute maximum), LMR51430 VIN (38 V absolute maximum) and every capacitor rating.
- **Regeneration:** braking energy returns through the enhanced Q1 to the pack.
- **Copper:** the battery nets are 2.0 mm on both layers.

### 5.2 Regulator

LMR51430XFDDCR (500 kHz, FPWM) in DDC, pinout GND/SW/VIN/FB/EN/CB. C6 is the bootstrap (100 nF 16 V). L1 is SRP7050WA-6R8M (7.9 × 7.3 mm, matches the footprint; Isat about 10 A typical). Ripple is about 0.73 A p-p at 12.6 V. Output capacitance is 3 × 22 µF 1210 plus 10 µF. C40 being DNP is acceptable: TI calls for no C_FF.

### 5.3 MCU

Power, VREF+, VBAT and decoupling are within 3–7 mm. NRST has a 10 kΩ pull-up, 100 nF and SW1. SW1's SamacSys footprint ties the across-body legs together; that is checked at bring-up. SWD goes to J3, and USART2 PD5/PD6 to J4.

All used pins were checked against ST's open pin data:

| Function | Pins | AF / channel |
|---|---|---|
| PWM | PA8, PA9, PA10 | TIM1_CH1/2/3, AF2 |
| Left encoder | PA0/PA1 | TIM2 CH1/CH2, AF2 |
| Right encoder | PA6/PA7 | TIM3 CH1/CH2, AF1 |
| IMU I²C | PB8/PB9 | I2C1, AF6 |
| ToF I²C | PB10/PB11 | I2C2, AF6 |
| UART | PD5/PD6 | USART2, AF0 |
| ADC | PB12, PA5, PC4, PC5, PA2, PA3 | IN16, IN5, IN17, IN18, IN2, IN3 |

The UCPD dead-battery pull-downs (PA9→PA8, PD1→PD0) have no effect here, because those pins are pulled low or are push-pull outputs. Strobe UCPD1/UCPD2_STROBE at startup anyway (already in the firmware handoff).

### 5.4 Drivers

PWP pinout and PH/EN mode are correct. VCP has 100 nF 16 V, CPH–CPL has 22 nF 50 V, and VM has 100 nF 50 V within about 3 mm plus 220/220/100 µF bulk. nFAULT has 10 kΩ pull-ups, VREF is a 10 k/10 k divider with 100 nF, and the EP has 15 thermal vias. C20's detour adds an estimated 10–15 nH, which is negligible at DRV8876 slew rates, so the earlier acceptance stands. U5's local copper is acceptable at the present ITRIP.

### 5.5 IMU and magnetometer

- **Load switch:** TPS22919 pins are correct. QOD through 100 Ω gives about 124 Ω discharge. Rise time is about 1.1 ms, within MEMSIC's 5 ms limit.
- **BMI270:** SDO→GND gives address 0x68, CSB→VDDIO selects I²C, ASDx/ASCx are open (allowed, Table 22), and the land pattern matches §8.3.
- **MMC5983MA:** CS→VDDIO, SDO→GND, address 0x30. CAP has 22 µF (minimum 10 µF). The pin sequence matches p.20.
- **I²C pull-ups** are on the switched rail. The firmware already keeps PB8/PB9/PC6/PC7 without internal pulls.

### 5.6 Sensors and inputs

- **Battery sense:** 100 k/10 k gives 1.145 V at 12.6 V. It sits after the switch, so there is no injection with the board off.
- **Bumpers and start:** 10 kΩ pull-up, 1 kΩ series and 100 nF. That is about 0.34 mA through the NKK GB215AP, within its 0.1 mA minimum.
- **ToF and cliff:** pin maps agree with the handoff's per-signal cable tables.

---

## 6. Assembly sequence

1. **R6/R7:** R7 = 18.0 kΩ (ordered), or R7 = 10 kΩ with a second 100 kΩ stacked on R6. Keep R4/R5 at 47.5 k / 10.2 k, and keep C40 DNP.
2. Print paste with the JLC stencil (0.10 mm) and inspect the deposits before placement, especially U2, U3 and U5–U7. Reflow the top side only.
3. Inspect and touch up the U5–U7 leads (F14). Check the U2 bridges and U3/U4 alignment.
4. Hand-solder the THT parts:
   - **J1, J2, J7 rotated 180°, after dry-fitting the 1792249 plugs.**
   - F1, C2, C21, C27, C32 (+ on the square pad).
   - J3–J17 and SW1.
   - Q1 (DMP3010) with ESD precautions, if it wasn't reflowed.
5. Mark polarity and pin 1 on the board and every cable: J1, J5, J6, J7.
6. Restore the fab-time `.kicad_pro` before any CAD edits, and record the DMP3010 substitution and the R6/R7 values in the build notes.

## 7. Staged bring-up

Use a bench supply on J1 with the Carling switch in J2. Raise the current limit only when a stage passes.

| Stage | Setup | Measure | Expected | Stop if |
|---|---|---|---|---|
| 0. Unpowered | DMM | TP2↔TP5; TP6↔TP5; NRST↔GND | > 40 kΩ settled; > 5 kΩ; > 9 kΩ | Any reading < 100 Ω; NRST ≈ 0 Ω means SW1 legs are wrong |
| 1a. Reverse | −12 V into J1, 50 mA | Supply current | < 1 mA | Real current |
| 1b. Power-up | 12.0 V, 100 mA | TP2 vs TP3; Q1 V_GS; TP6; idle current | Within 20 mV; −11.4 to −12 V; 3.39 ± 0.06 V; tens of mA | TP6 > 3.50 V or < 3.30 V; current at limit; anything hot |
| 1c. UVLO | Ramp 5→12.6→5 V | TP6 on/off points | §4.2 row for your divider | Chattering |
| 2. MCU | 12 V, 100 mA; ST-LINK sense only | SWD IDCODE; UART on J4 | Connects; D3 on | No SWD: check NRST and PA13/PA14 joints |
| 3. Sensors | Same | PC12→TP19; I²C1 scan; ToF enumeration | TP19 ≈ 3.39 V in about 2 ms; 0x68, 0x30; ToF at 0x2A/2B/2C | TP19 up with PC12 low |
| 4. Drivers, no load | 12 V, 300 mA | PC8 high: TP22/TP30/TP44; VREF; 20 % PWM at J5-1/2 | ≈ 3.39 V; 1.70 V; clean PWM | nFAULT low; warm driver |
| 5. One wheel | 12 V, 1.5 A | IPROPI at TP27; J5-4 voltage while running; 2 s stall; case temperature | 1.5 V/A, about 0.6 V at 0.4 A; **J5-4 ≥ 3.32 V**; clamps near 1.70 V; < 85 °C after 30 s stall | No regulation; > 85 °C; J5-4 < 3.30 V |
| 6. Pump | Same | TP45; flow direction | 0.44–0.66 V running; liquid moves toward the mop | Reverse flow: swap leads |
| 7. Pack | Tenergy, fuse, Carling | 20 switch cycles; full-load run; temperatures; resets during starts | Boots every time; fuse intact; no reset | Pack trips or resets: §4.9 / §4.2 |

## 8. Coverage

| Area | Checked | Method |
|---|---|---|
| Revision identity; ERC, DRC, parity | Yes | Hashes, diffs, KiCad 10.0.7 CLI with both project files |
| Power entry, reverse polarity, TVS, Q1 (both parts) | Yes | Netlist plus Diodes, Littelfuse and Carling data |
| Buck (pinout, FB, EN, L, C, boot, layout) | Yes | SLUSE95, pad geometry, Gerber renders |
| MCU (power, reset, debug, AF map, UCPD) | Yes | ST open pin data, ST note, netlist |
| DRV8876 ×3 | Yes | SLVSDS7B including PWP0016A drawing; copper dump |
| IMU, magnetometer, load switch | Yes | Bosch, MEMSIC and TI datasheets and land drawings |
| ToF, cliff, bumper, start, encoder interfaces | Yes | Netlist plus selected-module data in the handoffs |
| Connector mapping and mechanics | Footprint and CAD-note level | Fab outlines, courtyard overlap, v002 notes (I did not open the `.f3d` model) |
| Copper widths, vias, GND plane, spokes | Yes | pcbnew dump, Gerber renders |
| Stencil | Yes | Independent GBX vs F_Paste render |
| Purchased parts | Yes | Cart CSV and handoff Appendices N–P |
| Firmware plan | Compared | Firmware handoff (not compiled or run) |

## 9. Remaining uncertainties and the evidence that resolves them

1. **Inrush versus pack protection and fuse:** stage 7 test; Tenergy short-circuit threshold if obtainable; Littelfuse 297 melting I²t.
2. **Encoder supply drop under load:** stage 5 measurement at J5-4/J6-4.
3. **Real plug and cable-exit fit:** dry fit, or a print coupon of the Phoenix/F1 panel.
4. **Driver thermal performance and wet-mop load current:** stage 5–7 measurements.
5. **Magnetometer heading error with motors running:** on-robot calibration.

## 10. Next-revision improvements (not needed for these boards)

- Swap J1/J2/J7 to face the board edge in the layout, and keep F1 accessible.
- Key the motor/encoder connectors (JST-XH or Micro-Fit), or split motor power from the encoder signals.
- Set the EN divider to about 7–8 V. Give the encoders a dedicated, wider 3.3 V feed, or a 5 V rail.
- Add a 4.7–10 µF capacitor at U1 VIN/GND. Widen the VM fan-out to the pad width, and use 2 vias per motor output.
- Use solid connections for power GND pads.
- Add a keepout around the mounting holes.
- Strap IMODE explicitly (for example 20 kΩ for cycle-by-cycle with auto-retry).
- Give each driver its own nSLEEP, or route a dedicated stop input to TIM1 BKIN.
- Add inrush limiting (a P-FET gate RC soft-start with the body diode blocked by a back-to-back FET, or an eFuse).
- Add ESD protection on off-board lines.
- Use TI's 1.5 mm HTSSOP land for the drivers.
- Update the CAD BOM to DMP3010LK3, or keep DMP3007LK3 as the preferred part.

---

### Sources

- TI LMR51430 (SLUSE95): https://www.ti.com/lit/ds/symlink/lmr51430.pdf
- TI DRV8876 (SLVSDS7B), including PWP0016A: https://www.ti.com/lit/ds/symlink/drv8876.pdf
- TI TPS22919: https://www.ti.com/lit/ds/symlink/tps22919.pdf
- Bosch BMI270 (DS000-08), Table 22, §8.3: https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi270-ds000.pdf
- MEMSIC MMC5983MA Rev A, p.9, p.12, p.20: https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MMC5983MADatasheetRevA.pdf
- Diodes DMP3007LK3 (DS40137): https://www.diodes.com/assets/Datasheets/DMP3007LK3.pdf
- Diodes DMP3010LK3 (DS35716 Rev 7-3), local copy in `procurement/2026-10-11-main-board/datasheets/`
- ST STM32_open_pin_data: https://github.com/STMicroelectronics/STM32_open_pin_data
- ST community note on UCPD dead-battery pull-downs: https://community.st.com/stm32-mcus-products-25/stm32g0b0-writing-to-pd1-affects-pd0-136830
- Adafruit 1150: https://www.adafruit.com/product/1150
- C&K KSC2: https://docs.rs-online.com/ec9e/0900766b815a8f09.pdf
- Farnell SRP7050WA-6R8M listing: https://be.farnell.com/en-BE/bourns/srp7050wa-6r8m/ind-7-9x7-3x5-2mm-6-8uh-8-7a-shd/dp/4168155
- Cytron SPG30E-GR131, Tenergy 31012, Adafruit 3317, Pololu 4401, Carling V-series, NKK GB2 and Phoenix 1792249 figures are as cited in `docs/Mopbot_Running_Handoff.md` Appendices Q–R and the firmware handoff.

*Evidence files are in `evidence/`: ERC/DRC JSON for both project files, the readable netlist, the schematic BOM export, hashes, and the stencil render comparison.*
