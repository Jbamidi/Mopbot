# Right U6 motor and encoder assembly — 7 November 2026

User chooses U6 after successful brief U5 motion/encoder test. U6 was previously absent;
no new assembly assumed. Existing left_motor_burst image still controls U5, not U6.
PC8/nSLEEP is shared: do not issue its old motion command after installing U6.
Keep J5/J6/pump unplugged, supply/USB/external sources off for assembly.

## Solder order, skip only parts physically verified already installed

1. U6 DRV8876PWPR, HTSSOP16 with exposed GND pad17. Align actual pin1 marker to PCB
   pin1 triangle, not text orientation; reflow exposed pad with paste, not just external leads.
2. Resistors, all0805 +/-1%,1/8W: R19,R20,R21,R22,R23,R24=10k;
   R25=1.5k; R47=1k; encoder R40,R41=4.7k and R44,R45=1k.
3. Ceramic capacitors, all0805 X7R +/-10% ordered: C25,C26,C28=100nF50V
   (ordered50V covers schematic lower-voltage C28); C29=22nF50V; C38=10nF50V
   (ordered50V covers schematic10V C38). Nonpolar.
4. J6 Wurth61300611121,1x6,2.54mm vertical, then C27=220uF +/-20%,35V,
   lowESR105C PanasonicEEU-FR1V221BJ,5mm pitch. Negative stripe to GND pad2;
   positivepad1 to TP2. Verify pads electrically, not circle shading alone.

Do not add C30/R26 or other U7 parts. U6 IMODEpin7 intentionally floating.

## Unpowered checks, all sources off and capacitors discharged

Near probe-lead resistance: U6 pins9/15/16/EP17 toTP5; pin11 toTP2.
C29pad1 to U6pin14 CPL; C29pad2 to U6pin13 CPH. Neither pad intentionally GND.
Inspect pins13-16 for bridges, especially CPL14-GND15. Rising resistance from caps is
not by itself a short; report low stable readings both probe polarities.
C28pad1 to U6pin12 VCP; C28pad2 toTP2/VM. C25pad1 to U6pin5 VREF,
C25pad2 GND. R23/R24 divider VREF not VM.
J6:1 square->U6pin8 OUT1;2->pin10 OUT2;3->TP5;4->TP6;
5->TP40 through R44 approximately1k;6->TP41 throughR45 approximately1k.
J6 numbering runs opposite J5 in board coordinates; do not mirror by appearance.
Check resistance TP2-TP5 and TP6-TP5; stop on new stable near-short.
No motor harness or powered tests until this batch reported complete.

## Verified net map for later firmware

U6 pin1 PA9/U2-37/TP28;pin2 PD1/U2-51/TP29;
pin3 PC8/U2-48/sharedTP23;pin4 PD4/U2-54/TP30.
Right encoder PA6/U2-23/TP40 and PA7/U2-24/TP41; do not assume left TIM2 mapping.
Right current ADC PC4/U2pin25, TP33 viaR47 from TP34/U6pin6;
future firmware must verify MCU pin-name mapping before implementation.

Evidence: saved source netlist .local/reviews/2026-11-02-bringup-handoff/main-netlist.xml,
ordered procurement/2026-10-12-three-boards/DigiKey_cart_export.csv,
ordered-board pad mapping in board bring-up handoff. No CAD edits or new U6 firmware.

