# Mopbot symbols

STM32G071RBT6 is adapted from the installed KiCad 10.0.6 MCU_ST_STM32G0:STM32G081RBTx symbol. Pin-number mapping checked against ST DS12232 Rev 5 Figure 9 (LQFP64). Supply/reset names clarified; device name and datasheet changed. Alternate-function allocation still needs project-level validation.

Source library: https://gitlab.com/kicad/libraries/kicad-symbols
KiCad library license: CC-BY-SA 4.0 with KiCad libraries exception; see https://www.kicad.org/libraries/license/
Datasheet: https://www.st.com/resource/en/datasheet/stm32g071rb.pdf

The project sym-lib-table uses a relative path. Reopen KiCad after adding the library if it was already running. A CLI SVG export verified that the symbol parses; schematic/ERC validation remains required.

## LSM6DSLTR

Self-contained version of the installed KiCad 10.0.6 Sensor_Motion:LSM6DSL symbol, which inherits its geometry and pins from LSM6DS3. Inheritance was flattened and the value and datasheet set to LSM6DSLTR. All 14 pin numbers and functions were compared with ST LSM6DSL datasheet DocID028475 Rev 7, Table 2. Pins 10 and 11 are NC; leave electrically unconnected.

Datasheet: https://www.st.com/resource/en/datasheet/lsm6dsl.pdf

Footprint: Package_LGA:LGA-14_3x2.5mm_P0.5mm_LayoutBorder3x4y. Check the land pattern against the package drawing before fabrication. The KiCad library source and license above also apply to this symbol.

## DRV8876PWPR

Project-authored symbol based on TI SLVSDS7B Rev B, page 3, PWP package pin-function table: 1 EN/IN1, 2 PH/IN2, 3 nSLEEP, 4 nFAULT, 5 VREF, 6 IPROPI, 7 IMODE, 8 OUT1, 9 PGND, 10 OUT2, 11 VM, 12 VCP, 13 CPH, 14 CPL, 15 GND, 16 PMODE. Exposed thermal pad represented as pin 17 and must connect to GND. Charge-pump capacitor terminals use passive ERC types. Footprint intentionally unassigned pending land-pattern verification; the chosen footprint must number its exposed pad 17.

Source: https://www.ti.com/lit/ds/symlink/drv8876.pdf

## TLV803EA30DBZR
Project-authored from TI SLVSES2J Table 6-1, standard DBZ pinout: 1 GND, 2 active-low open-drain RESET, 3 VDD. Uses SOT-23 footprint. Source: https://www.ti.com/lit/ds/symlink/tlv803e.pdf

