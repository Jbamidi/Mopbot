# Power assembly batch,6November2026

Assembly instructions, not a record of installed parts or permission to energize. Board C MCU program/verify/run and restart reported passed; U5 plus left-driver passives reportedly soldered, unpowered checks/photo still pending. Power stage not yet reported assembled. No CAD changes.

Source: matching saved netlist `.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml`, ordered `procurement/2026-10-12-three-boards/DigiKey_cart_export.csv`, current firmware/bringup handoffs and October20 connector review. Actual bag/chip markings take precedence. All ceramic capacitor voltages below reflect ORDERED parts, not only schematic minimum labels.

## Prerequisites

Disconnect bench supply leads from J3/TP6/TP5 and unplug ST-LINK USB before soldering. After U1/L1 installed, no external3.3V injection under old MCU-only instructions; do not parallel regulator and bench/probe power outputs. Keep outputs-off MCU image, motors/pump/battery disconnected. Do not energize newly assembled power stage before visual and unpowered inspection. Preserve original R6/R7 bench baseline; rework not authorized/inferred.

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

## Optional indicator

R9=2.2kOhm +/-1%,1/8W0805 RC0805FR-072K2L, plus D3 red LED APT2012LSECK/J3-PRV0805. Skip if already fitted. D3 cathode/pad1GND; anode/pad2 goesR9, whose other end is logic rail. Not required for regulator operation.

Existing C9/C10/C11/C12 and reset parts stay installed. C14/C16/U8 belong to sensors, not this regulator batch. C21 etc belong to drivers, do not duplicate existing left-driver components. TP1-6 are PCB probe pads, no extra components required.

## Assembly order and gate

1. With all sources disconnected, confirm parts/values before placing; complete/retain U5 unpowered inspection.
2. U1 and small passives: R1-R7,C1,C3,C5,C6, then D1/D2. Check every polarized part and U1 pin1.
3. Large ceramics C4/C45,C7/C8/C46,thenQ1,L1; avoid hot-air movement of previous small joints. Use already agreed paste process with alloy consistency; unknown profile is not hidden-joint qualification.
4. Dry-fit J1/J2 with1792249 plugs FIRST; approved outward-facing mounting rotates headers180degrees relative to original footprint body, but nets remain tied to physical holes. Do not force inward plug access past fuse/Q1. Solder connector/holder and C2 by hand after heat-sensitive assembly; fuse removed.
5. J1 square PCBpad1 raw+ ->TP1; J1pad2 ->TP5/GND. J2pad1 ->F1 fused output; J2pad2 ->TP3/switched bus. J2 is an external switch loop: NEITHER terminal is ground. Physical screw-terminal sides can reverse with connector rotation; verify continuity through actual mating plug and label wires.
6. Report installed refs, Q1 actual identity, fuse/connector mounting and top/bottom photos. No power yet. Next batch numeric unpowered rail checks, U1 pin/net continuity, feedback/EN value verification and switch-loop plan; only then current-limited input power. Do not bypass fuse or attach battery/motor.

References: https://www.ti.com/lit/ds/symlink/lmr51430.pdf ; October20 review section4.1 connector orientation; procurement CSV. No exact actual settings/results inferred from this checklist.
