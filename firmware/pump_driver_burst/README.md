# Repaired U7 pump driver: one-shot unloaded bring-up

Prepared7November2026. CustomSTM32G071RBT6/DRV8876 only. No hardwareflash byagent.
User reports tornU7pads3/4 repairedwith30AWGjumperstoR29signalpad1(TP23)
andR28signalpad1(TP44),continuity/noadjacentbridgespass,asleepvoltagesallcorrect.
No photo/numericvoltages/current supplied; hiddenpad andmechanicalrepair notindependentlyqualified.
U5/U6populated;allJ5/J6/J7loads MUST beunplugged forfirstgate.

## Image

build/mopbot_pump_driver_burst.hex:1468flashbytes,64byteRAM.
SHA25688F44929F0294CC07E81ED11493EED94C1D3234A5B7E21DFC034CDA46C47A28A.
Bootasleep,command0,leftPA8/rightPA9GPIOlow,bothwheeldirectionslow,sensorsdisabled.
PumpPA10AF2TIM1CH3,20kHz20percent,PHhardwiredlogicpernetlist.
FaultPD8/U2pin40/TP44 (repairedU7pin4). EnablePC8/TP23shared(repairedU7pin3).
Command1at20000020 acceptedonce/reset,retained;5mswakegrace,nFAULTcheck,
400msPWMthencommonSleep/PWMlow. Noencoder/currentADC/readinessapplication.
Fault/illegaloutputregistersabort.IWDGstarts beforewake,nominal2.048s/noactive-refresh,
debugfreezecleared;actualhardwaretimeoutnotmeasured. Software400msnotguaranteedCPUhang.
Nooptionbytes/originalbenchfirmware/CADchanges. Noautomaticretry/reverse/dutyadjustment.

## Statusread20000000,size0x40,32bit (hex offsets)

00magic4D4F5050;04tick;08fault0OK/1exception/2outputmismatch/3pumpnFAULT/4watchdoginit;
0Coutputs_ok1(registerconsistencyonly);10/14/18/1Creservedzero(noencoder);
20command;24state1ready/2wake/3PWM/4done/5fault;28elapsedms;
2CpumpnFAULThigh1;30wakecountmax1;34reservedzero;
38dutypermille200duringPWM/0stopped;3Cwatchdogstarted.

## Firstgate: no pump or motors connected

1. Sourcesoff,J5/J6/J7unplugged,wirestrainreliefintact.12V50mAlimit,noexternal3.3V.
2. WorkingSTLINK/sharedground/VAPPsense,no probeoutputs;SWD100kHzNormal/SoftwareReset,
   programHEXwithverification. PowercyclethenHotplug100kHzread0x40.
3. Requiremarker4D4F5050,fault0,outputs_ok1,command0,state1,wake0,duty0.
   TP23/TP35near0V,TP44nearlogic,TP6establishedlogicrail,supplyCV.
4. Scopex1/DCgroundTP5tipTP35,1V/div10us/div,risingtrigger1.5VSingle.
   Issueonecommand1at20000020. Expect0-to-logicrail20kHz20percent(10ushigh/50usperiod),
   stopsafter400ms. Poststate4/fault0/nFAULThigh1/wake1/duty0,elapsed0x195=405ms.
   TP23/TP35lowafterdone. Savefull0x40statusandreportcurrent/CV-CC.
5. Forfullenvelopecapture,powercycle/resetwhileloadsstillunplugged,verifyready,
   100ms/divSingle,onecommand. Expect400msPWMand405msenablewindow.
6. CutinputforCC,heat,railabnormality/lostconnection,fault,unexpectedoutput or
   drivepersists>1s. Noimmediateretry/currentincrease/bypassfault.

Pump-specific supply/pump-label/spec/hose/loadconditions must be checked beforelaterloadtest;
no default assumptionthatwheel0.25A/20percentsettingissufficientforthepump.
No loadedpump,thermal/stall or repairedwiremechanicalqualification yet.

## Validation

Warning-freeARMGCCbuild,compiledARM/UnicornsimpleMMIOtests:HEX/BINvectors,
bootasleep,commandonce,correctCH3CCMR2/CCR3/CCER/AF,5/405msboundariesincludingwrap,
invalidcommand/norepeat,nFAULT/duty/channelcorruption/exceptionstop,IWDGsetup/noactive
refresh/initfailure,bothwheelPWMGPIOmodesanddirectionslow. Noactualtimer/driver/electrical
orhardwarewatchdog-resetmodel. Physicaltestsremainpending.
[ST datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf)Table13PA10AF2TIM1CH3;
[ST CMSIS header](https://github.com/STMicroelectronics/cmsis-device-g0/blob/master/Include/stm32g071xx.h);
savednetlist .local/reviews/2026-11-02-bringup-handoff/main-netlist.xml.
