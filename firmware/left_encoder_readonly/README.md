# Left encoder readback only,7November2026

**Hardware update,7November:** user screenshots establish encoder image running (magic4D4F5045,fault0,outputs_ok1) and count response1->FFFFF735(-2251), observedchanges8CD, TIM2CR1=11hex. InitialencoderresponsePASS;controlledbidirectional,stationarynoise/CPRchecksremainpending. Preparation-state claims below are historical. No motorcommand tested.

Custom STM32G071RBT6 Mopbot board only. New image is COMPILED/STATICALLY CHECKED, NOT YET HARDWARE TESTED. Built by adapting existing MCU outputs-off test in a separate folder; original source/binaries preserved. No driver wake, no PWM, no motor/pump motion command, no options/flash writes by application.

## Behavior

Preserves PC8nSLEEP low and PA8/9/10 PWM low; PD0/1 direction low, sensors disabled/ToFreset as prior. PA13/14SWD untouched,VREFBUFdisabled. No external clock/PLL. GPIO latches set low before output modes. Reset-time high-impedance remains; external pulldowns and disconnected loads are still required. Fault word is software diagnostic, not nFAULT or a physical pin voltage test.

Adds PA0/PA1AF2 to TIM2CH1/CH2,32-bit hardware quadrature(encoder mode3),PSC0,ARRFFFFFFFF,bothcaptureinputs enabled/noninverted,digitalfilters5. No encoder IRQs/DMA,polled status. External4.7k pullups(R38/R39) and1kseries(R42/R43),no internal pulls. Does not actively drive encoder signal pins. Count resets on boot; decrease belowzero displaysFFFFFFFF etc. No assumed outputshaftCPR,gear ratio/directioncalibration or speedestimate. `count_changes` counts observed changes,not exact edges. Status words are independently polled,not atomic snapshots.

## Prepare and flash

1. Motor harness unplugged. Confirm R38/R39=4.7k1%0805,R42/R43=1k1%0805,J5installed and unpowered mapping checks passed. Board input/buck/MCU/U5 baseline assembled, C40DNP. No external3.3V injection. Working secondSTLINK,senseVAPP/commonGND; no probe supply output. No motors/pump/remotes attached for initialflash.
2.12.0Vbenchinput viaJ1,existing50mAcurrentlimit/fuse/J2jumper. CheckTP6near3.3-3.4V,TP23<0.1V,CV/nounexpectedheat. StopCC/railcollapse/TP6>3.50V/heat; don't raise limit blindly.
3. CubeProgrammerNormal/Software reset,SWD100kHz. Program`build/mopbot_encoder_readonly.hex`,verifyafterprogramming,runafterprogramming. LeaveSkipEraseunchecked,nofulleraseoroptionchanges. HEXaddress0x08000000encoded. Expectverify/runlogs.
4.DisconnectGUI and reconnectHotplug. Read0x20000000,size0x20,32bit.

| Address | Word |
|---|---|
|20000000|4D4F5045 identifying encoder image (old image ends42)|
|20000004|Increasing millisecond counter|
|20000008|0 softwarefault|
|2000000C|1 output-latches-low check|
|20000010|TIM2encoder count,32-bit wraparound|
|20000014|RawA/B bit0=A,bit1=B;0..3|
|20000018|Observed count changes,not an edge total|
|2000001C|TIM2CR1 snapshot;CENbit0=1,DIRbit4maychange|

Withnoencoderconnected,A/Bshouldnormallybe3(externalpullups);noedgecountrequirementduringbootstartup. CheckJ5pin4-to3nearlogicrail andTP23<0.1V before attachingharness.

## Connect and observe encoder with driver asleep

1.Poweroff/disconnectUSBbeforepluggingmotorharness. Verifyactualwiringnotcoloralone: J5squarepad1redmotorOUT1,pin2blackmotorOUT2,pin3greenencoderGND,pin4blueencoderlogic+,pin5yellowA,pin6whiteB. Unkeyedconnector canreverse. MotorblackNOTGND. No12Vor5Vencoderpower.
2.Ifpossible use onlyencoderwires3-6andinsulatemotorwires1-2duringencoder-onlytest. Ifusingfullsix-wireharness,theoutputs-offimageandTP23lowmustalreadybeverified. Securemotor,andkeepallloadsotherthanthistestdisconnected. Motor must NOT move under its own power in this image.
3.Repowerinput,Hotplugreadsame32bytes. Check3.3Vrail/current/CV andTP23low. Stoponheat,unexpectedmotion,CCorrailabnormality.
4.Rotateaccessiblemotorshaftgentlyifitturnsfreely. Do not force high-ratio gearbox/outputshaft or usepliers/drill. If nofreelyaccessibleshaft,tellassistant; don't commandmotionyet.
5.Read countbefore/aftereachdirection. Expectcounterchangesanddirectionreversalchangescountsigntrend. A/Bstate canbe0/1/2/3;readingsmaymissfaststates. Atrestcountshouldsettle. No numericalCPRcriterionyet. Reportinitial/finalcounts,ABvalues,TP6/TP23/currentandanymechanicaldifficulty.
6.Optionaloscilloscope:groundsTP5only,10xDCtipsTP42/TP43,levelsneargroundandlogicrailwithphaseshiftwhileturning. No scopegroundtomotoroutputs.

Driverwake/unloadedbrake/raisedmotortestareseparatefuturebatch. NeedconfirmU6/U7populationbecausePC8enablesallinstalleddrivers. No motor firmware inthisimage.

## Local checks and identity

Warning-free ARM GCC Cortex-M0+ -Wall/-Wextra/-Werrorbuild;872byteflashpayload,32bytefixedRAMstatus;linkerchecksstackandstatus. ValidatedHEXchecksums/BINequivalence/flashbounds/stack0x20009000/Thumbresetvector0x0800010D. Inspecteddisassemblytimerwrites/outputinitialization. Nophysicalexecutionorsimulationclaim.

HEX SHA256:9AB260C1976707202649EE056C4D922E36F796B7A67019A2DBE9544F0971FB58

BIN SHA256:338E192B69C285DB0649F64B81A5D95B89443A2CEDD5559B2DCAF6AE23A92591

References: savednetlistanddocs/Mopbot_Firmware_Handoff.md(PA0/PA1AF2,J5),STcmsis-device-g0stm32g071xx.h,STSTM32G0HALencoderreferencehttps://github.com/STMicroelectronics/stm32g0xx-hal-driver/blob/master/Src/stm32g0xx_hal_tim.c . No vendorcodecopied/linked. Rebuildwith`./build.ps1`.
