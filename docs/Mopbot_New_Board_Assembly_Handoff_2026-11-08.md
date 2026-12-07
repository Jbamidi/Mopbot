# Mopbot — fresh-board soldering and bring-up handoff

**Updated:** 8 November 2026, America/Chicago.  
**Workspace:** `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot`  
**Current task:** Assemble a fresh physical PCB. The damaged board is set aside.  
**New-board label:** provisionally **Board D**; confirm the user's physical label. Assembly/power state has not yet been reported for this new board.  
**Canonical history:** `docs/Mopbot_Running_Handoff.md`. This focused entry point does not replace that history.

## 1. Start here in the new chat

The user explicitly chose to solder a new board now. Do not resume troubleshooting Board C unless asked. Do not treat a previous board's successful tests as passes for the fresh board.

Read this handoff, then `docs/Mopbot_Fresh_Board_Power_First_2026-11-08.md`. Ask briefly what, if anything, is already installed on the fresh board and whether it has ever been powered. Equipment is already known; only ask about changes or missing facts. Confirm which supply/probe and actual component bags will be used.

**First assembly batch: input/protection plus buck regulator ONLY. Leave U2 MCU, U3/U4 sensors, U5/U6/U7 drivers and U8 off until the power circuit passes inspection, unpowered checks and measured regulator startup/output checks.** The user wants to start soldering, so provide the ordered component list and a manageable soldering sequence, not a long planning questionnaire. If the board already has parts installed, inspect that actual state before proposing removal.

No battery, motors, pump, remote modules, USB/programmer or external 3.3 V source during first power-stage assembly. Stop after assembly for numeric unpowered checks before input power. There is no current authorization to energize a newly assembled board without that check.

## 2. Source precedence and files to read

Current user statements and actual installed parts/measurements outrank historical prose. The received board follows **ordered fabrication artwork**, not later CAD changes. Do not silently implement external-review recommendations.

All paths below are relative to the workspace:

| File/folder | Use |
|---|---|
| `docs/Mopbot_Running_Handoff.md` | Canonical recent stopping point and full history; newest entries first |
| `docs/Mopbot_Fresh_Board_Power_First_2026-11-08.md` | Exact first power-only batch, MPNs, tolerances and assembly order |
| `docs/Mopbot_Board_Bringup_Handoff_2026-11-02.md` | Ordered-board pin/TP map, review caveats; opening bare-board statements are historical |
| `docs/Mopbot_Firmware_Handoff.md` | Final-board interfaces and isolated bring-up firmware; old opening application status is historical |
| `PCB/reviews/2026-10-20_main_board_review/Mopbot_Main_PCB_Independent_Review_2026-10-20.md` | Read v2, especially connector access and R6/R7; recommendations are not installed reworks |
| `procurement/2026-10-12-three-boards/DigiKey_cart_export.csv` | Ordered MPNs; check actual bags/markings before soldering |
| `.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml` | Saved exported netlist for this bring-up baseline |
| `PCB/gerber_files/main_stm_board/` | Ordered-board fabrication/artwork reference |
| `PCB/main_stm_board/` | Design files for reference; do not edit |

The active project settings had regressed from fabrication-time settings. Do not restore `.kicad_pro`, alter CAD, regenerate and promote a different fabrication baseline, or apply the review's R6/R7 changes without authorization. Do not copy its conflicting stall, reverse-input or stress tests.

## 3. Equipment and assembly materials already known

- DMM, ordinary oscilloscope probe used at **x1** (do not assume x10 available), current-limited bench supply, waveform generator, microscope.
- JBC soldering iron, JBC **JTSE** hot air, Metcal **PCT-100-11** preheater with dial1–10. No external board thermocouple reported. A preheater dial position is not a measured PCB temperature.
- Reflow oven **Manncorp MC302**, stencil and soldering tools. No measured/TA-qualified oven profile was established in the latest manual-assembly work.
- Low-temperature pastes: **Chip Quik SMDLTLFP** syringe and **TS391LT250** jar, Sn42/Bi57.6/Ag0.4. Do not use generic lead-free reflow profiles. Unknown solder-wire alloy was used on the old board; do not infer mixed-alloy qualification.
- Working ST-LINK: serial prefix **55FF71065...**, firmware **V2J48S7**. Original probe prefix37FF70063... / V2J46S7 reported falsely low target voltage or failed attachment; prefer the working probe and verify actual cable pinout. Do not blindly firmware-update a clone.
- Parts were ordered for multiple boards, but remaining quantities/condition need confirmation. No new order authorized. Use known-good spare parts, not untested suspect parts removed from Board C.

## 4. First power-only bill of materials

Values below come from the saved netlist and ordered cart. Verify received parts. Ceramic ratings reflect ordered stock and can exceed schematic minimums.

## Input/protection:12 soldered pieces plus fuse insert

| Ref | Qty | Specification / package | Ordered MPN |
|---|---:|---|---|
| R1,R3 |2|10kOhm +/-1%,1/8W,0805|RC0805FR-0710KL|
| R2 |1|100kOhm +/-1%,1/8W,0805|RC0805FR-07100KL|
| C1 |1|100nF +/-10%,50V,X7R,0805|CC0805KRX7R9BB104|
| C3 |1|10nF +/-10%,50V,X7R,0805|CC0805KRX7R9BB103|
| C2 |1|470uF +/-20%,35V,low-ESR,105C,radial D10mm/5mm pitch|EEU-FM1V471|
| D1 |1|12V500mW Zener,SOD-123; cathode band to protected bus|BZT52C12-TP|
| D2 |1|Unidirectional15V standoff TVS,SMB; cathode band to protected bus|SMBJ15A|
| Q1 |1|P-MOSFET,30V,TO-252/DPAK; check actual marking|DMP3010LK3-13 ordered; schematic DMP3007LK3-13|
| F1 holder |1|MINI blade PCB holder|Keystone3568|
| J1,J2 |2|2-position5.08mm horizontal header; outward-facing approved mechanical orientation|Phoenix1757242|
| F1 insert |1|3A32V MINI blade; insert only after unpowered checks|0297003.WXNV|

R2/R3/C3 are battery ADC divider/filter, not switch control. Q1 pad1 gate,pad2/drain/tab switched-input bus,pad3 source protected bus. D1 cathode/pad1 toTP2, anode/pad2 toQ1 gate; D2 cathode/pad1 toTP2, anode/pad2 toGND. C2 positive to protected bus/TP2, negative stripe toGND/TP5. Do not infer device orientation from text alone.

## Regulator:13 soldered pieces

| Ref | Qty | Specification / package | Ordered MPN |
|---|---:|---|---|
| U1 |1|LMR51430XFDDCR,500kHz FPWM,6-pin DDC|LMR51430XFDDCR|
| R4 |1|47.5kOhm +/-0.1%,1/8W,0805|RT0805BRD0747K5L|
| R5 |1|10.2kOhm +/-0.1%,1/8W,0805|RT0805BRD0710K2L|
| R6 |1|100kOhm +/-1%,1/8W,0805|RC0805FR-07100KL|
| R7 |1|13.3kOhm +/-1%,1/8W,0805|RC0805FR-0713K3L|
| C4,C45 |2|10uF +/-10%,50V,X7R,2220|C5750X7R1H106K230KB|
| C5,C6 |2|100nF +/-10%,50V,X7R,0805|CC0805KRX7R9BB104|
| C7,C8,C46 |3|22uF +/-20%,16V,X7R,1210|CGA6P1X7R1C226M250AC|
| L1 |1|6.8uH +/-20%,shielded,7.9x7.3mm body|SRP7050WA-6R8M|

C40 stays DNP. C6 is bootstrap between U1-6 andU1-2; neither end is ground. U1 pin1GND,pin2SW,pin3VIN,pin4FB,pin5EN,pin6CB. R4/R5 give calculated nominal0.6*(1+47.5/10.2)=3.394V, not a measured result; R6/R7 kept unchanged for initial bench testing, not a battery-protection guarantee. Do not replace R4/R5 with nearest1% parts.


## 5. First soldering sequence

1. Inspect the new bare PCB under the microscope. Confirm no lifted pads, copper damage or contamination. Dry-fit actual J1/J2 plug/header combinations before soldering them.
2. Place U1, with its genuine pin-1 indicator aligned to the PCB pad map. Ordered U1 is **LMR51430XFDDCR**, not TPS54302 or a guessed substitute. The old board's marking was read as **4BXF**; actual package/bag identification takes precedence.
3. Solder small resistors **R1–R7**, and ceramics **C1, C3, C5, C6**. Verify the two precision feedback resistors before installation: **R4 47.5 kΩ ±0.1%**, **R5 10.2 kΩ ±0.1%**. Old printed codes were4752 and1022.
4. Install **D1 and D2** with verified cathode/net orientation. Then larger ceramics **C4, C45, C7, C8, C46**.
5. Install **Q1 and L1**, checking actual Q1 identity/pinout. Do not infer Q1 tab is ground: its tab/drain is the switched input bus.
6. Solder **J1/J2 and fuse holder**, dry-fitted with mating plugs facing outward as mechanically accepted on the earlier board. The symmetric two-hole connector can be rotated180degrees; determine polarity by actual PCB holes and continuity through the mating plug, not apparent left/right screw position.
7. Fit **C2**, negative stripe to its verified ground pad. Keep the fuse insert out until unpowered checks are complete. Optional LED **D3 + R9 (2.2kΩ ±1%,1/8W0805)** may be left off; it is not required for regulation.
8. Stop. Report actual installed references, substitutions/markings, photographs where needed, and numeric unpowered measurements before powering. Do not install MCU or driver circuits yet.

**C40 stays empty (DNP).** Keep **R6=100kΩ ±1%, R7=13.3kΩ ±1%** as the initial bench baseline. The review suggested alternatives, but none is automatically authorized for this fresh board. This divider is not qualified battery protection.

## 6. Probe map and first power gate

| Point | Net / check |
|---|---|
| TP5 | GND; normal DMM black probe / ordinary scope ground reference |
| TP1 | Raw J1 positive input |
| TP3 | Switched input after J2 loop, before Q1 protection |
| TP2 | Protected input bus, U1 VIN |
| TP6 | Regulated logic rail, nominal **3.394 V** |
| C6 pad1 | U1 pin6 CB bootstrap |
| C6 pad2 | U1 pin2 SW and L1 pad1 — **NOT GROUND** |
| L1 pad2 | Regulator output / TP6 |

U1 pins:1GND,2SW,3VIN,4FB,5EN,6CB. C6 bridges CB toSW; neither end intentionally goes to ground.

J1 squarepad1 -> rawpositive/TP1; J1pad2 -> TP5. J2 is an external maintained-switch loop: **neither terminal is ground**. A removable switch-loop jumper was used on Board C; it must be deliberately verified and recorded on the fresh board, not assumed installed. Do not bypass the fuse.

Q1 pad1 gate; pad2/drain/tab -> TP3; pad3/source -> TP2. D1 cathode ->TP2, anode ->Q1gate. D2 cathode ->TP2, anode ->GND. C2positive ->TP2, negative ->TP5.

Before any powered instruction, collect settled rail-to-ground resistance both probe polarities, probe-lead baseline, polarity/connector/fuse/switch-loop checks, and actual U1/C6/L1/feedback continuity. A charging beep is not a hard short; do not invent a universal resistance pass threshold.

Later controlled first power can use **12 V with an initially modest limit such as50mA**, after the gate and actual assembly are confirmed. It is not an instruction to power now. Confirm CV/current, TP2, TP6 and startup behavior with DMM/scope before adding the MCU. R4/R5 target is **0.6*(1+47.5/10.2)=3.394V**; the net name +3.3V is not a demand for exactly3.300V. Set acceptance/stop windows from the actual parts and datasheets. Stop for CC, unexplained heating, bad polarity, abnormal output or startup overshoot. Do not silently increase current to force startup.

Secure insulated supply/ground leads only with output off. No long exposed ground wire near C6/U1. Ordinary scope ground goes toTP5, never a switching node or motor terminal. Use DC-voltage mode for rail measurements, not current mode across a rail.

## 7. Later stages, only after the fresh power stage passes

1. MCU minimum circuit, then SWD attach/read, program/verify outputs-off custom-board firmware.
2. Sensors and inputs, using actual installed modules and required rail switching.
3. Each driver asleep/unloaded; then a short raised-wheel burst with encoder readback, one channel at a time.
4. Pump circuit and unloaded test; confirm actual pump model, wiring, tubing and supply needs before any pump load.
5. Combined loads, battery/charger/BMS, load/thermal/endurance and wet integration remain separate future work.

Do not reuse Board C's physical reworks on the fresh PCB automatically. For soldering use the ordered part tolerances and manageable batches; for testing always state probes, expected readings, stop conditions and what to report. Avoid repetitive tests once a gate is adequately established unless new assembly/failure creates a reason.

### Existing isolated firmware and assembly notes

| Artifact | Prior status / role |
|---|---|
| `firmware/mcu_bringup_outputs_off/` | Custom-board initial MCU test; all actuation off |
| `firmware/left_encoder_readonly/` | Prior left manual encoder test |
| `firmware/left_driver_unloaded/` | Prior wake/brake-only test; GUI token readback race documented |
| `firmware/left_driver_static_unloaded/` | **Full-static output test; NO MOTOR attached** |
| `firmware/left_motor_burst/` | U5 only, magic4D4F504D; 20kHz20%400ms, software stop + IWDG backup |
| `firmware/right_motor_burst/` | U6 only, magic4D4F5052; same bounded burst; right TIM3 counter16bit |
| `firmware/pump_driver_burst/` | U7 only, magic4D4F5050; prepared and code-tested; hardware flash/wake not confirmed before incident |
| `docs/Mopbot_Left_Motor_Encoder_Assembly_2026-11-07.md` | Exact U5/encoder parts and J5 mapping |
| `docs/Mopbot_Right_Motor_Encoder_Assembly_2026-11-07.md` | Exact U6/encoder parts and J6 mapping |
| `docs/Mopbot_Pump_Driver_Assembly_2026-11-07.md` | Exact U7 parts and historical pad repair |

Read each firmware README/source/build identity before later use. They are isolated test programs, not a completed robot application. Their status words are different; do not blindly copy a command/address interpretation from another image. IWDG configured backup is not a physically timed watchdog test.

**Never flash `firmware/motor_encoder_bench/` Nucleo/L298N binary on this custom board.** Keep all motor/pump outputs disabled except during an explicitly chosen test. SharedPC8nSLEEP wakes all populated drivers; keep non-target harnesses unplugged.

Custom J3 SWD:1logic/VTref sense,2SWDIO,3GND,4SWCLK,5NRST. ST-LINK needs shared ground and correct VAPP/VTref sense. Do not parallel its power outputs with another supply. Do not inject external3.3V while the buck/L1 remain connected.

## 8. Board C — preserve this exact stopping point, do not diagnose it now

- Prior individual brief motor tests passed before the incident: U5 encoder0->827 counts; U6 start1->863 (+862). Both completed at405ms including wake, fault0, PWM stopped; user reported CV/noCC at0.25A. These are channel demonstrations, not calibrated CPR, simultaneous-drive, stall or thermal qualification. Inventory earlier had one geared motor, not necessarily two separate motor units.
- C6 was earlier replaced after approximately1.9–2V regulator output; user reported recovery. Capacitor versus solder-joint root cause was never isolated.
- U7pads3/4 were torn during soldering. U7 was removed/reinstalled and actual leads were wired with30AWG to R29signalpad1/TP23 and R28signalpad1/TP44. User reported continuity/no adjacent shorts and correct asleep measurements. No final repair photograph or hidden-pad/strain-relief qualification.
- On8November, a ground wire attached to a testpoint touched **C6pad2/SW while energized**, with a spark. Rail short was then reported. Input setting/duration/transient waveforms are unknown; neither MCU damage nor regulator failure was established.
- User removed **both U1 and L1**. Latest requested-pair readings: **TP6-toTP5 approximately3Ω**, **C6pad2-toTP5 OL/OVLD**. This separates a remaining logic-rail short from the disconnected switching node, not its failed component.
- Board C is shelved unpowered. Do not transplant its parts without testing. Keep removed parts and loose wires labeled/separate.
- Low-voltage current injection was proposed, but **the user did not report performing it**. Do not invent a result or continue that procedure unless asked.
- No successful loaded pump, local/remote sensor or whole-robot validation was established in this sequence. Pump-specific firmware was prepared; its flash/wake status before the short remains unconfirmed.

## 9. Authorization and logging

User authorizes fresh-board assembly guidance, necessary isolated bring-up firmware preparation, and updates to bring-up logs/running handoff. Do not edit CAD, restore settings, commit/push, order parts or contact anyone without explicit authorization.

Keep `docs/Mopbot_Running_Handoff.md` canonical. Record each result with board identity/date, actual installed values/reworks, instrument settings, numeric readings and evidence level. “All correct” is a qualitative user report, not permission to fabricate numbers. Keep Board C's failure and new-board results separate. Mark unperformed steps pending.

## 10. Immediate response expected from the next assistant

After reading the sources, briefly confirm the fresh board's current assembly/power state. Then give the power-only parts and soldering order from sections4–5, in small batches with tolerances. Do not ask the user to re-explain the entire project. Do not restart Board C troubleshooting or begin by flashing a motor test. Stop at the unpowered inspection gate before first input power.
