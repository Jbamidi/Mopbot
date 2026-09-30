# Schematic review — 2026-09-15

## Verdict and scope

Saved KiCad project reviewed by exporting a netlist, running ERC, inspecting component values/assigned IC footprints and tracing the non-unconnected nets across all seven child sheets. The design is an unfinished prototype, not ready for fabrication or powered actuator testing. No schematic edits were made by this review. This is not a complete tolerance, transient, thermal, layout, or safety certification analysis.

Evidence: `../build/full-review.net` and `../build/full-review-erc.rpt` (generated locally, ignored by Git). ERC: 77 messages, 69 errors and 8 warnings. Most MCU errors are unfinished I/O, not 51 separate circuit faults.

## Confirmed issues

1. **Motor battery feeds are isolated.** The main power/buck net, `/Wheel Motor Drivers/VBAT_PROTECTED`, and `/Pump Driver/VBAT_PROTECTED` are three different nets. Connect their parent sheet pins using wires or attached matching local labels on the main sheet. Names inside separate child sheets do not join them automatically.
2. **Enable distribution is isolated.** Safety, wheel, and pump `ACTUATORS_ENABLE` are three separate nets. The safety net currently ends at R37; it does not reach U5/U6/U7 pin 3. Main-sheet isolated labels/hierarchical label also generate warnings. Use actual sheet pins and attached wires/local labels.
3. **Control interfaces unfinished.** Left/right PWM, direction and fault signals and pump PWM/fault have no MCU connection. Battery sense and three current outputs also lack MCU connections. Encoders and remaining robot sensor interfaces have not been implemented in these sheets.
4. **U9 footprint is wrong for the named part.** Saved value is `lSN74LVC1G08DBVR` (stray leading `l`); footprint is SOT-23-6. SN74LVC1G08DBVR needs the five-pin DBV footprint. Correct the value and use a verified SOT-23-5 land pattern if retaining this part.
5. **U10 footprint is wrong.** SN74HCS00DR is SOIC-14; saved footprint is three-pad `Package_TO_SOT_SMD:SOT-23`. Update all units consistently to the appropriate SOIC-14 land pattern. U8 SN74HCS74DR has no assigned footprint; it also uses SOIC-14. Renaming a symbol does not fix its footprint.
6. **BOM incomplete.** U11 value remains generic MAX6816 rather than selected MAX6816EUS+T. Q1, L1, U5/U6/U7 have no assigned footprints. Many passives/connectors also need assignment. F1 has no fuse selection; D1 is a Zener placeholder. C2/C21/C27/C32 and R18/R25/R32 remain TBD.

## Electrical/design concerns

### Safety output edge rate

SAFETY_RESET_n is an open-drain output pulled up by 10k R36 and loaded by two HCS74 inputs, the LVC1G08 input, and wiring. SN74LVC1G08 requires input transition rate no slower than 10 ns/V at 3.3V. Its input alone is typically 4 pF: 10k × 4pF = 40ns RC time constant before adding other loads. The full reset net is consequently a credible slow-edge violation; a worst-case compliant edge is not demonstrated. Use Schmitt conditioning or an appropriate Schmitt-input final gate and recheck drive/power-off specifications. This concern originates in the proposed circuit, not user wiring.

Source: https://www.ti.com/lit/ds/symlink/sn74lvc1g08.pdf

### Reset and ARM sequencing

The Boolean sequence is coherent: reset clears both memories; debounced press clocks U8B=1; release clocks U8A from U8B. Both presets are tied high. Held, settled ARM through reset does not create a press edge. TPS3808 CT resistor selects a specified 180–420ms reset-release delay; MAX6816 EUS debounce is specified 20–80ms. This handles a settled transition pending before STOP release, but arbitrary new activity near reset deassertion remains asynchronous and is not proven by comparing those two delays. Contact bounce extending into that boundary and recovery/removal timing need consideration.

Power-ramp operation below the logic ICs' specified supply range and fast brownouts are not guaranteed by the schematic/Boolean model. Ioff at zero supply is not a guarantee of glitch-free output at every intermediate voltage. Scope ACTUATORS_ENABLE and all driver nSLEEP pins during tests, initially with motor power disconnected.

Sources: https://www.ti.com/lit/ds/symlink/tps3808.pdf ; https://www.analog.com/media/en/technical-documentation/data-sheets/MAX6816-MAX6818.pdf ; https://www.ti.com/lit/ds/symlink/sn74hcs74.pdf

### Actuator operation

Drivers are correctly wired for PH/EN with PMODE grounded and IMODE open. VREF dividers yield approximately 1.65V. Current limits cannot be determined until IPROPI resistors are chosen. Verify actual motor and pump stall/running currents, driver dissipation and PCB thermal design; 3.5A is not a continuous-current guarantee. Re-arming can immediately drive a motor if firmware leaves PWM active. Add/document an intentional firmware start policy and preferably hardware-state readback. No MCU reset or watchdog currently clears the hardware armed latch. Disabled drivers coast; this circuit is not a battery disconnect or a redundant safety system.

Source: https://www.ti.com/lit/ds/symlink/drv8876.pdf

### Power path

Fuse, connector, wiring and MOSFET ratings must be coordinated with total motor starting/stall current. Bulk capacitance, TVS transient energy and motor-generated bus voltage require calculations. The TVS alone does not establish a suitable braking-energy design. Verify Zener behavior and gate protection with the selected device, including tolerances.

Buck nominal feedback calculation is consistent: 0.596 × (1 + 45.3k/10k) = 3.296V. That does not validate stability, 10uH inductor saturation/RMS current, effective ceramic capacitance, load steps or thermal performance. Check the final BOM and layout against the TPS54302 design requirements. Regulator EN undervoltage lockout does not disconnect the raw battery loads.

Source: https://www.ti.com/lit/ds/symlink/tps54302.pdf

Battery divider produces approximately 1.145V at 12.6V battery voltage. Its eventual ADC interface must address a live battery while MCU 3.3V is off. Driver current outputs also require an ADC/power-sequencing review before connection.

## Connections checked and consistent

- Battery connector → fuse → main switch → Q1 drain; Q1 source supplies the main protected bus. Gate resistor and Zener connectivity agree with the drafted reverse-polarity stage.
- Buck BOOT capacitor is between BOOT and SW; inductor joins SW to +3.3V; FB divider returns to ground.
- MCU supply/ground, reset button, SWD PA13/PA14 and debug UART PD5/PD6 follow the selected mapping. Pin-function/firmware and full package qualification are separate tasks.
- I2C PB8/pin62 reaches both sensor SCL pins and R10. PB9/pin63 reaches both SDA pins and R11. PC6/pin38 reaches IMU INT1; PC7/pin39 reaches magnetometer DRDY. Both hidden sensor ground pins are in GND.
- Each driver output reaches its own connector without left/right/pump output-net merging. Charge-pump capacitors, local bypasses, VREF dividers, nFAULT pull-ups and nSLEEP pull-downs connect as intended. PGND, GND and exposed pads are grounded.
- Safety supervisor MR/CT/supply/reset connectivity, debouncer input/output, both flip-flop clocks/D/clear/preset pins and output AND-gate connectivity match the latest revision. R37 is now 100 ohms. Safety sheet ERC has no reported messages; this is not dynamic validation.

## Recommended completion order

1. Correct mismatched package/value fields; do not transfer these footprints to PCB unchanged.
2. Join main-sheet battery and enable nets and verify exported endpoints.
3. Resolve safety output edge conditioning and document/test reset-boundary behavior.
4. Finish MCU allocation and remaining encoder/sensor interfaces.
5. Select actual motor/pump current limits, bulk capacitors, protection parts and footprints.
6. Clear real ERC faults; add PWR_FLAG only after confirming the actual source nets. Do not hide unfinished GPIO errors with arbitrary no-connect flags.
7. Complete footprint/pad mapping, layout-dependent power/thermal checks and bench validation before release.
