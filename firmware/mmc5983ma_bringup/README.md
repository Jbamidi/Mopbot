# U3 MMC5983MA bring-up

Custom STM32G071RBT6 Mopbot only. Separate image; existing BMI270/motor/pump programs unchanged.
User reports U3/C14/C17 assembled, unpowered checks high resistance/continuitypass and enabled
shared-rail voltages/bus levels correct/CV. U3 powered communication not yet established.

Source prepared8November2026 America/Chicago. Build/test before flashing; agent-session ARM compiler
previously launch-blocked by DLL relocation. build.ps1 includes image-integrity and compiled ARM
state-machine tests with register-transfer mocks; no real I2C/timing/sensor validation claimed.

## Setup

All J5/J6/J7loads unplugged. Existing J1 input12V50mA; no external3.3V injection.
Known-good STLINK/sharedGND/VTrefsense; probe power outputs disconnected.
Program build/mopbot_mmc5983ma.hex Verify+Run; reconnect Hotplug.
Read0x20000000,size0x80,32bit. Marker4D4F5047,fault0,outputs_ok1,state1,sensoroff0.

## Single32bit commands at0x20000020

1: deliberate shared-rail power,50ms off wait then20ms settling,state2. No bus drive until cmd2.
MeasureTP17/19 near main3.37V,CV,no heat. Shared rail powers BMI270 too; this image does not
configure BMI270, which remains in reset-default suspend state after powercycle.
2: eight ProductID register2F reads at7bitaddress30,requireID30; requireOTPdone statusbit4.
SetBW00/allaxes,continuousmodeoff,initialSET and10mswait,enableAutoSR,thenstate3 sampling.
Each sample commands AutoSR+TM_M, polls measurement-done with finite30poll limit,reads7bytes,
unpacks18-bit XYZ and subtracts131072center. Poll intervals100ms plus transfers.
The next TM_M command resets measurement-done. Interrupts are disabled, so the
firmware does not issue an extra write-one-to-clear transaction to STATUS (08).
INT disabled; TP16 level not an interrupt-function test. No heading/calibration calculation.
3: releasebus then sensoroff,state4. Powercycle for fresh trial. Physical supplyoff for immediate stop.
All bus/register errors latch fault,releasebus/remove power; no automatic retry.

## RAM hexadecimal offsets,128bytes

|Offset|Meaning|
|---|---|
|00|magic4D4F5047|
|04|polled tick_ms|
|08|fault0OK;1exception,2outputmismatch,3busidle,4SCLtimeout,5addressNACK,6registerNACK,7readaddressNACK,8wrongID,9dataNACK,10OTPnotready,13measurementtimeout (codes decimal)|
|0C|outputs_ok1 register consistency only|
|10|ProductID30hex|
|14|good ID reads8|
|18|buslevels bit0SCL bit1SDA|
|1C|stage1ID,2OTP/init,3ready,4measure,5read,6framecomplete|
|20|command|
|24|state1offready,2poweredwaiting,3sampling,4offdone,5faultoff,6initializing|
|28|sensor_on0/1 software latch|
|2C|7bitaddress30hex|
|30|IDattempts8|
|34|lastID30hex|
|38|initialOTP/statusbyte; bit4shouldbe1|
|3C|reserved0|
|40,44,48|signed centeredmagneticX,Y,Z; raw18bit minus131072|
|4C,50,54|unsigned raw18bitX,Y,Z (0..262143)|
|58|samplecount increasing|
|5C|sampletick approximate|
|60|lastmagneticSTATUS; bit0done|
|64|initial manualSETcount1; not total internalAutoSR cycles|
|68|frame sequence; even complete,odd updating|
|6C|measurement-status polls|
|70|lastI2Cregister|
|74|initializationwrites completed1 (NOT readback of write-only controls)|
|78,7C|reserved0|

Sensitivity16384counts/G; centeredcounts/163.84 givesmicrotesla. Earth-field readings depend
on orientation/location and nearby board metals/inductor/wires. Do not demand specific axis values.
First check stable stationary readings/sample progress,then rotate board gently with secured leads
and all actuatorloads unplugged. Avoid strong magnets. No saturation/interference/heading
accuracy or calibration qualification implied. Physical rails and current remain checks.

No actuator assertion path; sensor may remain on if CPU halts (no watchdog in this non-actuating test).
Single firmware handles commands sequentially; physical supplyoff cuts power during a transaction.

Primary source: MEMSIC MMC5983MA RevA, registermap/dataformat/SETRESET/measurement sequence:
https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MMC5983MADatasheetRevA.pdf
