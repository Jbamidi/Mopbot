# U6 right motor / encoder bring-up

Prepared7November2026 for custom STM32G071RBT6 / DRV8876 PCB. Physical tests pending.
HEX build/mopbot_right_motor_burst.hex,1712bytes,64byteRAM.
SHA256610A0E9DC9BAB151A80796C87648CF7B15BDC32146EF812975BD8D7E2DE249F5.
Do not use Nucleo/L298N firmware. U5 remains populated; U7 remains absent unless reported.

## Behavior

Boot: common nSLEEP PC8 low, leftPA8 and pumpPA10 GPIO-low, both directions low.
Right encoder PA6/PA7 AF1 -> TIM3 CH1/2 hardwarequadrature,16-bit CNT/ARR0xFFFF.
RightPWM PA9 AF2 -> TIM1 CH2,20kHz20percent; direction PD1; nFAULT PD4.
Left/pump PWM remain GPIO-low and TIM1 CH1/3 disabled even during right test.
Common nSLEEP wakes populated U5 too; J5 must remain unplugged.
Command1 at20000020 accepted once/reset, retained for GUIverification. Five ms wake grace,
abortnFAULTlow,400ms PWM then sleep. IWDG /64 reload1023 nominal2.048s, no refresh
while waking/driving, debug freeze cleared. Timeout unmeasured physically; do not halt.
No duty/current adjustment/reverse or automatic retry. Reset clears command.
No analog current sensing, calibratedspeed/CPR or complete-system control.

## Status (hex offsets), read20000000 size0x40 32bit

00 magic4D4F5052;04 tick;08 fault0normal/1exception/2output-registermismatch/3rightnFAULT/4IWDGinit;
0C outputs_ok registerconsistency1;10 right16bitencoder_count;14 A/B bits0/1;
18 observedcountchanges(notexactedges);1C TIM3CR1;
20 command;24 state1ready/2wake/3PWM/4done/5fault;
28 elapsedwakewindowms;2C rightnFAULThigh1;30 wake_countmax1;
34 startencoder_count;38 dutypermille200duringPWM,0stopped;3C watchdogstarted.
Counter0->FFFF in reverse is normal16bitwrap, not negative32bit FFFFFFFF.

## First gate: flash and manual encoder, NO command

1. Sources/USBoff,J5/J6/pump unplugged.12V50mAlimit,noexternal3.3V.
2. WorkingSTLINK sharedGND/VAPPsense,SWD100kHzNormal/SoftwareReset;programHEXverify.
   PowercyclethenHotplug100kHzread0x40;requiremarker4D4F5052,fault0,outputs1,
   command0,state1,wake0,duty0;TP23andTP28low,TP6establishedlogicrail,currentCV.
3. Sources/USBoff,connectsamepreviouslyverifiedmotor/encoderharnessONLYJ6,
   squarepad1OUT1/red,2OUT2/black(NOTGND),3GND/green,4logic/blue,
   5A/yellow,6B/white. Verify actual harness continuity/orientation, not colors alone.
4. Raised/free motor,12V50mA asleep. ReconnectHotplug,doNOTwritecommand.
   Readstatusatrest,manuallyturnfreeaccessible shaft gently,readagain;
   countat+10shouldchange,oppositeturnreversestrendincluding16bitwrap,
   stationarycountstable. Do not forcehighratiogearbox. Driverremainsasleep.
5. Reportstatus/counts/current/CV-CC and TP23low before any wakecommand.
   StopCC,heat,railchange or motorpoweredmotionwithoutcommand.

## Second gate: unloaded PWM, after encoder pass

Sourcesoff,unplugJ6,keepJ5/pumpunplugged.12V50mA.
Coldboot/readinitialready. Scopex1/DCgroundTP5tipTP28,1V/div10us/div,
rising1.5VSingle. Onecommand1at20000020 yields20kHz20percent400ms.
Secondcoldboot/commandwith100ms/divforenvelopeifneeded,stillunloaded.
Expect0-to-logicrail,10usHIGH/50usperiod,stops~400ms;state4/fault0/wake1/duty0.
TP23lowafterdone. Cutpowerifdrivepersists>1sec,CC,heat,fault/unexpectedbehavior.
This confirmsPWM not all staticoutput/chargepump capabilities; no motor until reportedpass.

## Third gate: raised motor, later

Afterunloadedpass,sourcesoffconnectverifiedJ6only.12V0.25Ainitiallimit,
startupasleep/CV,statusready,one400ms20percentburst. Reportmovement,CV-CC,current,
fullstatusandencoderstart/end. Do not raise current/duty or immediatelyretry ifCC/no start/fault.
No stall,endurance,simultaneousmotors or pump testing. Bulkcapcanprovidecurrentbeyondinputlimit.

## Validation

Warning-freeGCCbuild and compiledARM/UnicornMMIO tests:HEX/BIN/vectors,
bootasleep,correctTIM1CH2CCR/CCMR/CCER/AFandTIM3encoderregisters,16bitreadback,
5/405msboundariesincludingtickwrap,noretrigger/invalidcommand,nFAULTbefore/duringdrive,
dutycorruption/exceptionstop,IWDGsetup/noactiverefresh/initfailurestaysasleep.
Not modelofrealperipheraltiming/driver,electricalbehaviororwatchdogreset.
[ST datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf)Table13AFmapping;
[ST CMSIS header](https://github.com/STMicroelectronics/cmsis-device-g0/blob/master/Include/stm32g071xx.h);
saved netlist .local/reviews/2026-11-02-bringup-handoff/main-netlist.xml forboardconnections.
Noagenthardwareflash;allright-channelphysicaltestsremainpending.

## Encoder response evidence,7November2026

Two user screenshots:marker4D4F5052,fault0,state1,wake0,command0.
Count0->0x7A0=1952,observedchanges0x7A8=1960,TIM3CR1=0x11.
Manual encoder response confirmed;stationary/opposite-direction trends not explicitly reported.
UnloadedPWM and powered right motor remain pending.

## Unloaded PWM evidence,7November2026

User frequency/duty qualitativePASS. RAMmarker4D4F5052,fault0,state4,elapsed0x195=405ms,
wake1,duty0,nFAULT1,watchdogstarted1. No numeric scope values/full-envelope capture supplied.
First raised right-motor test is next; no powered right-motor rotation yet reported.

## First powered U6 burst sample,7November2026

User noCC. Active screenshotstate3,elapsed0x67=103ms,fault0,duty0xC8=200permille,
encoder58,start1 (delta57 at sample),wake1,connectedtarget3.30V.
Capture is during burst, NOT completion; await unchanged-image poststate4/duty0.

## First powered U6 burst COMPLETE/PASS,7November2026

Final screenshotmarker4D4F5052,fault0,outputs_ok1,state4,elapsed0x195=405ms,
nFAULT1,wake1,duty0,watchdog1. Encoder0x35F=863,start1,delta+862counts.
Prior user noCC. Both wheel channels now individually demonstrated; no simultaneous/load/stall/thermal qualification.
Power down before disconnecting J6; no additional motor command required now.
