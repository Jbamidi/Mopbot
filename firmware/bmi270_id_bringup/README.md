# BMI270 U4 power and identity test

For the custom STM32G071RBT6 Mopbot board. Separate image; all previous motor and pump programs preserved.
U4/U8 and U4-only passives reported assembled; unpowered checks and disabled-supply checks reported pass/CV.
U3 not required. No sensor initialization/config upload, acceleration, gyro, interrupt or self-test yet.

## Build status

Source prepared 8 November 2026 America/Chicago. Initial build BLOCKED: Windows failed to start installed
ARM GCC with WinError623 / Illegal System DLL Relocation. No HEX produced or compiled-code test pass claimed.
Run build.ps1 locally; successful compilation, image checks and compiled-code tests must precede flashing.
The build script uses the existing STM32CubeIDE ARM GCC and local Unicorn test dependency.

## Power and flash

All J5/J6/J7 loads unplugged. Existing input circuit J1 at12V/50mA; no external3.3V injection.
Probe outputs disconnected; use verified target-voltage sense/sharedGND/SWD.
Flash build/mopbot_bmi270_id.hex with Verify+Run, then reconnect Hot plug.
Read0x20000000,size0x40,32bit. Initial marker4D4F5049,fault0,outputs_ok1,state1,sensor_on0,
command0,chip_id0,good_reads0. Tick must increase. TP23/20/28/35 and TP17/19 below0.1V.

## Commands

Write a single32bit word at0x20000020; values retained for GUI readback.
1: accepted only in state1.50ms off wait,raisePC12,20ms startup wait,state2. Bus remains input/no pulls.
Measure blackTP5,redTP17 thenTP19: both near main rail3.37V; TP6stable,CV,no unexpected heating.
No software ADC rail verification; user measurement is required before command2.
2: accepted only in state2. PB8SCL/PB9SDA open drain/no internal pulls; slow software I2C below50kHz
at resetHSI16 (actual rate not measured). Eight reads of register0x00 at7bitaddress0x68; expected0x24.
STOP+2ms delay separates register-pointer write from read for suspend-mode write-access timing.
State3 if eight matching IDs; supply remains on. On bus/NACK/ID error,releasebus then poweroff/state5.
3: releasebus,poweroff,state4. Powercycle to begin again. No retry or scan built in.
Do not edit arbitrary GPIO registers or run code from a command address.

## Status offsets hexadecimal

|Offset|Meaning|
|---|---|
|00|magic4D4F5049|
|04|polled tick_ms|
|08|fault0normal,1exception,2output mismatch,3bus not idle,4SCLtimeout,5write-addressNACK,6registerNACK,7read-addressNACK,8wrongID|
|0C|outputs_ok1 register check, not physical measurement|
|10|chipID expected24hex after successful read|
|14|good_reads expected8|
|18|bus levels bit0SCL,bit1SDA; expected3 with poweron/pullups|
|1C|stage1idle,2writeaddr,3register,4readaddr,5data,6readcomplete,7allcomplete|
|20|command0initial,1power,2read,3off|
|24|state1offready,2poweredwaiting,3IDpass,4offdone,5faultoff|
|28|sensor_on0/1 software latch|
|2C|address68hex|
|30|read attempts expected8|
|34|lastID24hex|
|38/3C|reserved0|

All actuator PWM/direction/enable remain low. No watchdog needed for this non-actuating diagnostic;
sensor may remain powered if CPU halts, so use physical supply cutoff on abnormal current/heat/rail behavior.
Do not infer full sensor functionality or all hidden-joint integrity from ID alone.

Sources: saved board XML and firmware handoff; Bosch BMI270 datasheet Rev1.6 sections4.4,5.2.1,6.5:
https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi270-ds000.pdf
