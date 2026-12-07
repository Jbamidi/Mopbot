# U7 pump-driver assembly — 7 November 2026

User chooses soldering pump driver next after individual U5/U6 motor tests.
Assembly only; pump remains unplugged, no pump firmware/load test authorized by this checklist.
Sources/USBoff,J5/J6/J7loads unplugged. Do not issue existing rightmotorcommand afterassembly:
PC8nSLEEP is common and wakes all populated drivers. U7 PHpin2 is permanently tied tologicrail.

## Solder order — verify actual installed refs before adding duplicates

|Order|References|Ordered specification|
|---|---|---|
|1|U7|DRV8876PWPR,HTSSOP16+exposedGNDpad17|
|2|R26,R28,R29,R30,R31|10kOhm +/-1%,1/8W,0805,RC0805FR-0710KL|
|3|R32|2.2kOhm +/-1%,1/8W,0805,RC0805FR-072K2L|
|4|R48|1kOhm +/-1%,1/8W,0805,RC0805FR-071KL|
|5|C30,C31,C33|100nF +/-10%,50V,X7R0805,CC0805KRX7R9BB104|
|6|C34|22nF +/-10%,50V,X7R0805,C0805C223K5RACTU|
|7|C39|10nF +/-10%,50V,X7R0805,CC0805KRX7R9BB103|
|8|J7|Phoenix1757242,2pin5.08mm,matchingplug1792249|
|9|C32|100uF +/-20%,50V,lowESR105C,PanasonicEEU-FR1H101,3.5mmpitch|

Ordered50V ceramic covers schematic16V C33 and10V C39. Ceramics nonpolar.
U7actualpin1marker must alignPCBpin1triangle. Exposedpad17 requires soldertoGND,
notjustvisibleleadfillets; usepreviousverifiedassemblytechnique, no new heating recipe assumed.
C32positivepad1->TP2,negativepad2->TP5. Checkactualhole continuitybeforeplacement;
negativebodystipe toGND,notcircle shading alone.
J7mayfaceoutward inacceptedprototypeassembly; identifyactualpad/hole numbers electrically,
notleft/right screwpositions. Pin1->U7pin8OUT1, pin2->U7pin10OUT2, neitherisGND.
R27/R33 areToFbuspullups,NOTpumpdriverparts. IMODEU7pin7 intentionallyunconnected.

## Unpowered checks before power

Inspectorientation/adjacentbridges,especiallyU7pins13-16.
C34pad1->U7pin14CPL;pad2->pin13CPH. NeitherintentionallyGND.
CheckC34eachpad-toTP5resistancebothpolarities,notastablenearshort.
C33pad1->U7pin12VCP;C33pad2->TP2/VM.
C30pad1->U7pin5VREF andR30/R31junction;pad2GND.
U7pin11->TP2;9/15/16/EP17->TP5;pin2->TP6;pin3->TP23.
J7pin1->U7pin8;J7pin2->U7pin10,nearprobe-leadresistance.
CheckTP2-toTP5andTP6-toTP5resistancefornewnearshort,capchargingnotitselfshort.
Recordactualmeasurementsbeforepoweredbatch. Noexternal3.3V injection orR6/R7changes.

## Later testpoint map (not powered-test instruction)

PWMTP35/U7pin1/PA10U2pin42;faultTP44/U7pin4/PD8U2pin40;
commonenableTP23/U7pin3/PC8;rawcurrentTP45/U7pin6;
filteredcurrentTP46/U2pin26PC5. VREFR30/R31about halflogic.
R32current-senseresistor2.2k differs from wheels1.5k;retainorderedpumpvalue.
Newpump-specificfirmwareandunloadedgatebeforeanypumpconnection.

Evidence: saved netlist .local/reviews/2026-11-02-bringup-handoff/main-netlist.xml,
ordered procurement/2026-10-12-three-boards/DigiKey_cart_export.csv,
ordered-board mapping in board bring-up handoff. No new assembly/pump result inferred.

## Pad damage reported,7November2026 — power gate blocked pending repair

User reports U7pads3/4 ripped. No photo/extent/repair yet. Pin3 sharednSLEEP TP23/R29pad1;
pin4pumpnFAULT TP44/R28pad1. Separate signaljumpers may be possible after inspection;
do not bridge3/4 or tie3to3.3V. Check remainingtrace/MCU/pulldown/pullup continuity.
Allsources/USB andactuatorloads disconnected pending identified/repaired/verifieddamage.

Removal now photo-confirmed: emptyU7footprint,damagedrightsignalpadregion,fluxobscuresextent.
No reinstall/jumper yet. Next gentleIPAclean and remainingnetcontinuity, no scraping/wickingloosecopper.

RemainingnetcontinuityuserPASS:TP23toU5/U6pin3/R29signalpad,TP44toR28signalpad.
Plannedrepair:replacementU7onintactpadsandthermalpad;fineinsulatedseparatejumpers
actuallead3toTP23,lead4toTP44,strainreliefafterverification. Notinstalledyet.
VerifyactualleadconnectionsandTP44toU2pin40afterrepair;no power untilunpoweredchecks.

## Jumper repair installed, user report7November2026

User reports wires soldered,continuitypasses,noadjacentpinshorts after choosingresistoranchors.
Intendedlead3->R29pad1/TP23 andlead4->R28pad1/TP44,30AWGinsulated.
No completedrepairphoto/strainreliefverification;unpoweredrails and asleep powergatepending.
Do not issue old rightmotorcommand becausePC8nSLEEP wakes repairedU7 too.
