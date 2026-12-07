# Mopbot Board B - MCU-only external-supply test plan

Date: 5 November 2026. User is taking a second bare board for hand assembly while teammate pastes/places the full board (Board A). Label second board Board B; no assembly/test result inferred. No regulator, driver, sensor or whole-board qualification follows from MCU-only success.

## Populate this batch

| Reference | Part | Purpose |
|---|---|---|
| U2 | STM32G071RBT6, LQFP64 | MCU; all 64 leads soldered and inspected |
| C9, C11, C12 | 100 nF X7R, 0805; ordered 50 V parts acceptable | Local logic-rail decoupling |
| C10 | 10 uF 35 V X7R, 1206 | Local bulk decoupling |
| R8 | 10 kOhm 1%, 0805 | NRST pull-up |
| C13 | 100 nF X7R, 0805 | NRST capacitor |
| J3 | 1x5 2.54 mm header | Custom SWD connector |

Eight physical pieces total. Suggested hand-solder order: U2, C9/C11/C12, C10, R8, C13, J3. Optional later: SW1 KSC223G LFG manual reset; D3 red LED with R9 2.2 kOhm supply indicator. No LED firmware control. C41/R49/R50/J17 are start-button circuitry and not required. C40 remains DNP. No external crystal or added BOOT strap needed for initial SWD connection.

### MCU replacement screening, 5 November

Photo offers STM32F103C8 (LQFP48) and STM32F401RBT6 (LQFP64): neither is a direct U2 replacement. F103 has a different footprint. F401 shares nominal 10x10 mm LQFP64/0.5 mm pitch but incompatible pin assignments: its reset is pin7 and VSSA/VREF- pin12, whereas this board supplies pin7 and routes reset to pin12. Use exact STM32G071RBT6/TR or same-function higher-temperature STM32G071RBT7/TR first. STM32G081RBT6 is a close candidate pending full used-pin/peripheral and build verification; STM32G071R8T6 has only 64 KB flash and needs an appropriate linker configuration and fit check. No alternate installed or approved for testing; no new electrical results. Existing low rail voltage does not establish a failed MCU.

Sources: ST STM32G071RB, STM32G081RB and STM32F401RB datasheets, and ST STM32G071RBT7 product/store listing. https://www.st.com/resource/en/datasheet/stm32g071rb.pdf ; https://www.st.com/resource/en/datasheet/stm32g081rb.pdf ; https://www.st.com/resource/en/datasheet/stm32f401rb.pdf ; https://estore.st.com/en/stm32g071rbt7-cpn.html .

Leave U1 and L1 absent, along with Q1/F1/power connectors and all drivers/sensors/remaining circuitry for this batch. In particular, do not install L1 or connect battery/input power while injecting external logic power. Do not transfer external-injection instructions to a populated Board A, where reverse current through the buck is possible.

## Unpowered checks

Pin-1 visual aid: `docs/assembly/STM32G071_Pin1_Top_View.png`, top view with genuine identifier at lower-left and pin 1 the leftmost bottom-row lead; pin64 is the adjacent lowest left-row lead. Numbering is counterclockwise. Artwork orientation must follow actual U2 pad1/silkscreen triangle; lower-left is a viewing orientation, not universal board direction. Source footprint has pad1 at local(-5.675,-3.75), triangle near(-5.75,-4.16); ST TN1433 section4.4 describes LQFP64 5W marking. Diagram is illustrative, no actual chip photograph/pin1 confirmation or solder result yet.

### Hand-solder tooling plan (requested 5 November; no completed work reported)

User has JBC iron, hot air and a desoldering pump setup. Prefer JBC iron for all eight pieces: microscope, rigid board holder, ESD precautions, electronics flux, 0.3-0.5 mm flux-cored solder wire, suitable tweezers and 1-1.5 mm fluxed wick. Suggested small chisel/mini-hoof ~0.8-1.2 mm for U2; ~1-2 mm chisel for passives/J3, selected to touch metal without levering leads. Starting iron temperatures are process suggestions, not package limits: Sn63/Pb37 320 C (adjust 300-330 C), SAC305 350 C (adjust 330-350 C). Actual solder-wire alloy, tip geometry and flux/wick availability requested but unconfirmed. JBC general guidance says most work succeeds at 350 C or less and discourages exceeding 370 C: https://www.jbctools.com/faq-general-questions.html . Do not increase temperature blindly to overcome dry/oxidized tip or poor contact.

Do not apply TS391LT250 paste for the wire/iron route. If Board B already has Sn/Bi paste, stop and identify it before changing alloys, particularly before adding leaded solder. Low-temp paste manufacturer example 165 C board reflow peak is distinct from iron or hot-air station setpoint; no universal hot-air dial setting specified without model/nozzle/temperature measurement. Hot air is unnecessary for this iron-only build. Reserve pump/desoldering gun for through-hole J3 corrections; use fluxed fine wick on U2 bridges rather than spring-pump impulse or large vacuum nozzle on fine-pitch leads.

U2 procedure: confirm pin 1; very lightly pre-tin one corner pad, flux pads, position and tack corner, inspect every row, tack opposite diagonal; recheck alignment before soldering remaining leads. Feed tiny solder amounts at lead/pad junction or use controlled lightly loaded drag technique. Target brief ~1-2 second contacts as working technique, not guaranteed allowed dwell. Stop and allow cooling if a joint does not wet promptly; inspect/refresh flux/contact before retry. Remove bridges with fresh flux and wick, minimal downward force, lifting iron/wick together while molten; never pull cold stuck braid. Verify each apparent adjacent short against schematic because MCU pins6/7/8 intentionally share supply and common grounds may exist elsewhere.

Passives: lightly tin one pad, tack correct-value component with tweezers flat/centered, solder other end then reflow first if needed; do not push or lever hot ceramic. Use same selected wire alloy throughout. J3: solder one end pin from bottom, inspect straight seating/pin numbering, correct if needed, then solder remaining pins. Inspect and follow unpowered checks before power. No new physical result entered.

No supply/probe/USB-UART attached. Inspect all U2 leads with microscope for alignment, bridges, opens and bent leads. Confirm U2 pin 1 against PCB pad 1. DMM continuity: U2 pins 6 (VBAT), 7 (VREF+) and 8 (VDD/VDDA) each to J3-1; U2-9 (VSS/VSSA) to J3-3; U2-12 to J3-5; U2-45 to J3-2; U2-46 to J3-4. Expect near shorted-probe baseline on each intended net; different MCU signal pins need not all be mutually isolated. J3-1 to J3-3 must not show unexplained persistent near-zero resistance; charging/semiconductor readings are not universal pass/fail thresholds. J3-5 to J3-1 has R8 10 kOhm path, possibly influenced by MCU. Allow C13 to settle. Optional reset button must not hold NRST shorted in released state.

## External power only

Supply output off; independently set/verify 3.30 V and current limit 50 mA. Short leads, secure connections: supply positive TP6 (logic rail), negative TP5 (GND). J3-1 and J3-3 are alternate supply pads if TP access inconvenient; do not confuse J3-1 with a programmer power output. No input power or other loads attached; ST-LINK disconnected for first rail check.

Enable supply and watch CV/CC. Black DMM on TP5/J3-3; red on TP6/J3-1, then J3-5. Target stable ~3.30 V rail and reset high near rail. Initial working acceptance window 3.20-3.40 V; investigate outside, not MCU absolute rating. Stop on CC, rail collapse/oscillation, unexpected heat/odor, or rail above 3.40 V; do not increase limit blindly. Record measured voltage/current and reset before attaching debug. No temperature test by touching live leads.

## Debug connector contract

J3 pad 1 is square; count along single row. Mapping: 1 target rail reference, 2 SWDIO (PA13/U2-45), 3 GND, 4 SWCLK (PA14/U2-46), 5 NRST (U2-12). Verify actual ST-LINK/V2 variant and pin labels before physical hookup. Genuine probe VTref connects to J3-1 as sense only; a clone pin labeled 3.3 V may instead be a power OUTPUT, which must remain disconnected. External bench supply powers this board. SWDIO/SWCLK/GND/NRST connect by function, not assumed ribbon order. No 5 V or probe supply output attached.

First debugger goal: STM32CubeProgrammer SWD connection, conservative 100-400 kHz, connect-under-reset available, read STM32G071/128 KB identification and flash information. No option-byte/protection changes or Nucleo/L298N bench binary. After rail/device results, use a reviewed custom-board outputs-off image for program/verify/reset testing (PC8 low, PA8/PA9/PA10 low; SWD preserved; VREFBUF disabled). Device ID alone is not completed flash-write/readback verification.

## Evidence

Saved MCU sheet SHA256 538a29fe2b2f4b05ee0e5f5c26f8131832c0dfc07a9f0573701cf6e4ddab5186 and board c920881753dbd800371a36a088ba5d7fdc84c15f8fe14687d0840927e3551a76 rechecked unchanged 5 November. Nets verified from matching 2 November XML. Manufacturer references: https://www.st.com/resource/en/datasheet/stm32g071rb.pdf and https://www.st.com/resource/en/application_note/an5096-getting-started-with-stm32g0-series-hardware-development-stmicroelectronics.pdf . No CAD edits, firmware flashing or power test performed by assistant; this is manual guidance.
