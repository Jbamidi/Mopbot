# Mopbot first-board placement checklist — 2026-11-02

Suggested handling order, not a completed assembly record. Use the saved final 2026-10-12 DigiKey cart for ordered MPNs. Every populated electrical reference is included once. Work left-to-right through each row. Verify package markings, pin 1 and polarity against PCB pad numbers before placement.

**Before reflow: 109 SMT parts. C40 stays empty. Original R6=100 kOhm/R7=13.3 kOhm is the selected initial bench baseline; startup/battery performance untested.**

| Order | Part/value | Place in this order |
|---|---|---|
| 1 | MMC5983MA | U3 |
| 2 | BMI270 | U4 |
| 3 | TPS22919DCKR | U8 |
| 4 | LMR51430XFDDCR | U1 |
| 5 | STM32G071RBT6 | U2 |
| 6 | DRV8876PWPR | U5, U6, U7 |
| 7 | 47.5 kOhm, 0.1%, 0805 | R4 |
| 8 | 10.2 kOhm, 0.1%, 0805 | R5 |
| 9 | 13.3 kOhm, 1%, 0805 | R7 |
| 10 | 100 Ohm, 1%, 0805 | R52 |
| 11 | 1.5 kOhm, 1%, 0805 | R18, R25 |
| 12 | 2.2 kOhm, 1%, 0805 | R9, R27, R32, R33 |
| 13 | 4.7 kOhm, 1%, 0805 | R10, R11, R38, R39, R40, R41 |
| 14 | 100 kOhm, 1%, 0805 | R2, R6, R51, R53, R54 |
| 15 | 1 kOhm, 1%, 0805 | R36, R37, R42, R43, R44, R45, R46, R47, R48, R50 |
| 16 | 10 kOhm, 1%, 0805 | R1, R3, R8, R12, R13, R14, R15, R16, R17, R19, R20, R21, R22, R23, R24, R26, R28, R29, R30, R31, R34, R35, R49 |
| 17 | 10 nF, ordered 50 V X7R, 0805 | C3, C37, C38, C39, C43, C44 |
| 18 | 22 nF, 50 V X7R, 0805 | C23, C29, C34 |
| 19 | 100 nF, ordered 50 V X7R, 0805 | C1, C5, C6, C9, C11, C12, C13, C17, C18, C19, C20, C22, C24, C25, C26, C28, C30, C31, C33, C35, C36, C41 |
| 20 | 1 uF, 25 V X7R, 0805 | C15, C42 |
| 21 | Red LED APT2012LSECK/J3-PRV; check polarity | D3 |
| 22 | 12 V Zener BZT52C12-TP; check cathode | D1 |
| 23 | SMBJ15A TVS; check cathode | D2 |
| 24 | DMP3010LK3-13; check pin mapping | Q1 |
| 25 | 10 uF, 35 V X7R, 1206 | C10 |
| 26 | 22 uF, 16 V X7R, 1210 | C7, C8, C14, C16, C46 |
| 27 | 10 uF, 50 V X7R, 2220 | C4, C45 |
| 28 | KSC223G LFG SMT reset switch; match terminal layout | SW1 |
| 29 | 6.8 uH SRP7050WA-6R8M | L1 |

SW1 is an SMT KSC223G LFG, verified from its local footprint and manufacturer KSC2 series information: https://www.littelfuse.com/products/switches/tactile-switches/ksc2 . Correct orientation is determined by terminal layout, not by assuming all four legs are separate.

**After reflow, cooling and microscope inspection: hand-solder these 20 board pieces. Do not populate them before the SMT oven run.**

| Order | Part/value | References |
|---|---|---|
| 30 | Debug, UART and motor/encoder headers | J3, J4, J5, J6 |
| 31 | JST XH headers; match keyed orientation | J8, J9, J12, J13, J14, J15, J16, J17 |
| 32 | Phoenix 1757242 headers; verified outward dry-fit orientation, meter terminal mapping afterward | J1, J2, J7 |
| 33 | Keystone 3568 fuse holder; leave blade fuse out until checks | F1 |
| 34 | 220 uF, 35 V electrolytic; match + PCB mark and capacitor - stripe | C21, C27 |
| 35 | 100 uF, 50 V electrolytic; match polarity | C32 |
| 36 | 470 uF, 35 V electrolytic; match polarity | C2 |

C40: DNP. TP pads and H mounting holes: no components. J10/J11 and R55 do not exist in this active design. F1 row denotes the separate holder; the 3 A blade fuse is inserted later, before controlled input-power testing after unpowered checks.

Ceramic capacitors and resistors are nonpolarized. Do not substitute lookalike capacitor values. Ordered 50 V 0805 100 nF and 10 nF parts cover the lower voltage ratings shown at some schematic references.

Inspect each IC before surrounding it with parts. Stop on uncertain identity/orientation, missing paste, bridges, or damaged leads. Reflow only after TA confirms the exact TS391LT250 low-temperature profile and oven setup. Keep board unpowered after reflow until inspection and unpowered measurements pass.

Source: .local/reviews/2026-11-02-bringup-handoff/main-netlist.xml; procurement/2026-10-12-three-boards/DigiKey_cart_export.csv; local SW1 footprint. Reference coverage checked automatically: 129 populated electrical references once each, plus C40 excluded and TP/H not populated. No CAD changes or physical assembly implied.
