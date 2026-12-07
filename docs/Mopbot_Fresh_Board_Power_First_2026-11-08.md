# Fresh-board power-only assembly — 8 November 2026

New board is provisionally Board D, separate from damaged Board C. User chooses fresh assembly and may return to C later. This is a plan, not a report of assembly or powered results. Install only input/protection and buck components first; leave MCU, all motor/pump drivers and sensors absent until regulator output is measured and checked for startup behavior. No new CAD/Git/order actions.
Source: matching saved netlist `.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml`, ordered `procurement/2026-10-12-three-boards/DigiKey_cart_export.csv`, current firmware/bringup handoffs and October20 connector review. Actual bag/chip markings take precedence. All ceramic capacitor voltages below reflect ORDERED parts, not only schematic minimum labels.

## Prerequisites

All sources, USB and loads disconnected during assembly. Use known-good spare parts; do not transplant suspect parts from Board C without testing. No external3.3V supply when U1/L1 are installed. R6/R7 baseline remains100k/13.3k; not battery protection qualification. Keep battery/motors/pump absent. No MCU or drivers to protect during first regulator test. Bare-board visual and connector/stencil fit remain to be checked for this physical board; previous-board passes do not transfer.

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

C9/C10/C11/C12 and reset parts are for the later MCU batch; leave them and MCU absent for this first power-only stage. C14/C16/U8 belong to sensors, not this regulator batch. C21 and the other driver components belong to later batches; leave them off this fresh board for now. TP1-6 are PCB probe pads, no extra components required.

## Assembly order and gate

1. With all sources disconnected, inspect the fresh bare board and confirm parts/values before placing. Do not install U5 or other drivers yet.
2. U1 and small passives: R1-R7,C1,C3,C5,C6, then D1/D2. Check every polarized part and U1 pin1.
3. Large ceramics C4/C45,C7/C8/C46,thenQ1,L1; avoid hot-air movement of previous small joints. Use the actual paste alloy and verify joint reflow; no fixed hot-air/preheater recipe was thermocouple-qualified in this chat. Do not assume the station setpoint equals joint temperature.
4. Dry-fit J1/J2 with1792249 plugs FIRST; approved outward-facing mounting rotates headers180degrees relative to original footprint body, but nets remain tied to physical holes. Do not force inward plug access past fuse/Q1. Solder connector/holder and C2 by hand after heat-sensitive assembly; fuse removed.
5. J1 square PCBpad1 raw+ ->TP1; J1pad2 ->TP5/GND. J2pad1 ->F1 fused output; J2pad2 ->TP3/switched bus. J2 is an external switch loop: NEITHER terminal is ground. Physical screw-terminal sides can reverse with connector rotation; verify continuity through actual mating plug and label wires.
6. Report installed refs, Q1 actual identity, fuse/connector mounting and top/bottom photos. No power yet. Next batch numeric unpowered rail checks, U1 pin/net continuity, feedback/EN value verification and switch-loop plan; only then current-limited input power. Do not bypass fuse or attach battery/motor.

References: https://www.ti.com/lit/ds/symlink/lmr51430.pdf ; October20 review section4.1 connector orientation; procurement CSV. No exact actual settings/results inferred from this checklist.

## Board identity and preserved fault record

Board C is shelved unpowered: U1 and L1 removed; TP6-toTP5 reported3ohm,
C6pad2-toTP5OVLD after groundwire-toSWspark. U7pads3/4 torn and repairedwith
30AWGjumpers to R29/R28 signalpads. Rootcause/failedcomponentsunknown.
Low-voltageinjection was proposed but user did NOT report performing it.
Keep removedparts separately labeled. Do not overwrite C results with new-board results.

For fresh board, secure insulated test leads only with poweroff; no long bare ground wire
near C6/U1. C6pad2 is SW, not ground. Verify regulator before installing MCU.
Stop after assembly and report beforepower. We will do numeric unpowered checks,
then controlled12Vinput with fuse/switch-loop and scope/DMM output checks.
Target approximately3.394V with R4=47.5k0.1% andR5=10.2k0.1%; keep C40DNP.
