# Left U5 motor/encoder assembly,7November2026

User explicitly chooses completing ONE left motor plus encoder as next stage. This lists assembly and unpowered checks, not powered motion authorization. Existing MCU outputs-off firmware has no encoder counter or motion routine; new reviewed firmware required for readback/motion. Original Nucleo/L298N bench image must not be used on custom board.

## Additional pieces expected

Based on reported MCU/power/U5 assembly, only these5 pieces are expected missing; actual installed refs must be checked before soldering duplicates.

| Reference | Qty | Full spec | Ordered MPN |
|---|---:|---|---|
| R38,R39 |2|4.7kOhm +/-1%,1/8W,0805,pullups|RC0805FR-074K7L|
| R42,R43 |2|1kOhm +/-1%,1/8W,0805,series|RC0805FR-071KL|
| J5 |1|1x6 male2.54mm vertical header|Wurth61300611121|

Solder four resistors first, thenJ5; all sources/USB unplugged and capacitors discharged. J5 squarePCBpad1; no reverse insertion protection. No encoder capacitors added;C35/C36 are unrelated, not encoder filter parts.

## Complete left-driver check list

All already reported as assembled, not independently photographed/qualified:

| Reference | Spec |
|---|---|
| U5 | DRV8876PWPR,HTSSOP16+exposedGNDpad17 |
| R12-R17 |10kOhm +/-1%,1/8W0805 |
| R18 |1.5kOhm +/-1%,1/8W0805 |
| R46 |1kOhm +/-1%,1/8W0805 |
| C20,C22,C24 |100nF +/-10%,ordered50V,X7R0805 |
| C23 |22nF +/-10%,50V,X7R0805 |
| C37 |10nF +/-10%,ordered50V,X7R0805 |
| C21 |220uF +/-20%,35VlowESR105C,radial5mm pitch,negative stripeGND |

Power-input/buck and priorMCUdecoupling/reset/J3 remain installed. C40DNP. No other drivers/sensors necessary. U5pad7IMODE intentionally unconnected, not a missing resistor. Do not rework previous acceptance or infer hidden-pad wetting from sleep checks.

## J5 contract and unpowered checks

| PCB pin | Project harness color,verify actual | Net | Unpowered check |
|---|---|---|---|
|1 square|Red|U5OUT1|toU5lead8 nearprobebaseline|
|2|Black|U5OUT2|toU5lead10 nearprobebaseline|
|3|Green|EncoderGND|toTP5 nearprobebaseline|
|4|Blue|Encoderlogicpower|toTP6 nearprobebaseline|
|5|Yellow|EncoderAraw|throughR42 toTP42 approximately1kOhm,notdirectshort|
|6|White|EncoderBraw|throughR43 toTP43 approximately1kOhm,notdirectshort|

Use resistance mode for series1k paths; do not expect a continuity beep. Other in-circuit paths may affect readings. R38pullup onrawA,R39onrawB,bothto+3.3V. MCUencoderPA0physical17/TIM2CH1(AF2),PA1physical18/TIM2CH2(AF2). These resistors do NOT convert5Vencodersignals. Motorblack is drivenOUT2,NOTground. Check cableconnectorfacesandwireentry orientation; redend must mate actualPCBpad1. Verify cablecontinuity before plugging, not color alone.

## Stage gates

1. Report actual5-piece installation and unpowered6-pin checks before connecting motor harness. Keep12V/STLINK/external3.3V disconnected during soldering/checks.
2. Confirm U5only versusU6/U7installed before sharedPC8nSLEEPactivation.
3. Existingoutputs-offimage remains until reviewed replacement prepared: first encoderreadbackwithdriverasleep,thenunloadeddriverwake,thenboundedlowdutyraisedmotor. No benchbinary,stall/reverseinput/pumptest.

Evidence: saved sourceXML `.local/reviews/2026-11-02-bringup-handoff/main-netlist.xml`, firmwarehandoffJ5contract, orderedCSV `procurement/2026-10-12-three-boards/DigiKey_cart_export.csv`. No CAD/commits/orders or assembly measurements byassistant.
