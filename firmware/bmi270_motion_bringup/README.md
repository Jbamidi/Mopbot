# BMI270 motion bring-up

Custom STM32G071RBT6 Mopbot only. Previous ID and driver images preserved.
U4 ID test physically passed: eight reads0x24, fault0; shutdown state4/sensoroff0.

Source prepared; no hardware motion-data test yet. Agent compiler previously failed to launch
with Windows DLL relocation error. Run build.ps1; require successful compile and checker PASS
before flashing build/mopbot_bmi270_motion.hex. Tests use mocked register transfers, not real
I2C/sensor/timing. Official Bosch config/license/original source retained in vendor/; origin.json hashes.

## Setup and commands

All J5/J6/J7 loads unplugged. J1 input12V50mA, existing fuse/J2, no external3.3V injection.
Verified STLINK VTref sense/sharedGND, no probe power outputs. Flash Verify+Run, reconnect Hotplug.
Read0x20000000,size0x80,32bit. Initial magic4D4F504A,fault0,outputs_ok1,state1,sensoroff0.

Single32bit command at0x20000020, retained for GUI readback:
1: power sensor, state2. Measure TP17/TP19 near mainrail3.37V,TP6stable,CV before command2.
2: readID, disable advanced power-save, INIT_CTRL0, upload8192-byte Bosch config in32-byte
chunks with word-addressed INIT_ADDR, INIT_CTRL1 once,100ms wait,requireINTERNAL_STATUS1.
Configure100Hz accel+/-4g,100Hz gyro+/-500dps; verify settings/power/error readback.
State6 initializing; +64 config-byte count reports progress. Slow GPIO bus can take tens of
seconds; allow up to60s initially. State3 streams raw motion with data-ready checks.
3: releasebus then sensoroff,state4. Command handled after bounded transfer/init completes;
physical input cutoff remains immediate stop. Powercycle for a fresh initialization.

No actuation path. Faults remove sensor power; no automatic retry. Stop for CC/heat/rail abnormality.
No independent watchdog in this non-actuating diagnostic; sensor may remain on if CPU halts.

## RAM offsets hexadecimal

|Offset|Meaning|
|---|---|
|00|magic4D4F504A|
|04|polled tick_ms|
|08|fault0OK;1exception,2outputs,3busidle,4SCLtimeout,5addressNACK,6registerNACK,7readaddressNACK,8wrongID,9dataNACK,10initstatus,11sensorerror,12settings,13staledata (codes decimal)|
|0C|outputs_ok1 software latch check|
|10|chipID24hex|
|14|good ID reads1|
|18|buslevels bit0SCL bit1SDA|
|1C|stage1ID,2prepare,3upload,4initstatus,5settings,6complete|
|20|command|
|24|state1offready,2poweredwaiting,3streaming,4offdone,5faultoff,6initializing|
|28|sensor_on0/1|
|2C|7bitaddress68hex|
|30|IDattempts1|
|34|lastID24hex|
|38|INTERNAL_STATUS expected1|
|3C|ERR_REG expected0|
|40,44,48|accelX,Y,Z signed32bit sign-extended raw16bit|
|4C,50,54|gyroX,Y,Z signed32bit sign-extended raw16bit|
|58|sample counter|
|5C|sensor time24bit,39.0625us per tick|
|60|last sensorSTATUS|
|64|configbytes2000hex=8192|
|68|sequence; even completed frame, odd updating|
|6C|not-ready polls|
|70|last I2Cregister|
|74|settingsreadback verified1|
|78,7C|reserved0|

Host poll period50ms plus transaction duration; not guaranteed100Hz host sampling. At rest
acceleration vector magnitude roughly8192counts=1g; gyro near zero plus bias/noise,65.6counts/degree/s.
FFFFxxxx can mean negative raw data. Tilt swaps gravity components; rotation changes gyro.
RAM reads not atomic: repeat odd/inconsistent sequence snapshots. All loads unplugged and leads
secured before moving board. No interrupt/selftest/calibration/magnetometer qualification inferred.

Bosch BMI270 datasheet Rev1.6 sections4.4/5.2 and normal-power example:
https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi270-ds000.pdf
Config: https://github.com/boschsensortec/BMI270_SensorAPI/blob/master/bmi270.c
