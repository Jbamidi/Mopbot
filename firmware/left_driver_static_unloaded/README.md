# Unloaded static H-bridge output test — 7 November 2026

**NEVER CONNECT A MOTOR OR PUMP WHILE USING THIS IMAGE.** This is an intentional full-static-output voltage test, NOT low-duty motor firmware. J5 must be physically unplugged. U6/U7 are confirmed absent. Shared PC8 enables all driver footprints. No right/pump drive output is enabled by this code.

New image prepared/compiled/tested locally; not yet physically flashed or qualified. Existing encoder/wake-brake images preserved. Prior wake/charge-pump/brake measurements reported correct after user removed a solder bridge associated with CPL/C23; exact repair endpoints and numeric postrepair values were not supplied.

## Setup and program

1. With source output off and probe USB unplugged, remove J5 harness completely. All other loads/battery disconnected. Secure3A fuse/J2 jumper retained. No external3.3V injection with U1/L1 installed.
2. Working second ST-LINK with shared GND, VAPP sense and SWD signals; probe power outputs disconnected. Bench input J1=12.0V,50mA initial limit. Stop on sustained CC, rail collapse/TP6>3.50V, unexpected heat or odor; do not raise limit blindly.
3. CubeProgrammerNormal/SoftwareReset,SWD100kHz/AP0. Program `build/mopbot_static_unloaded.hex` with Verify and Run enabled; leave SkipErase unchecked; no options/full-chip erase command. Initial application state is asleep, not drive.
4. Disconnect GUI/reconnect Hot plug and read0x20000000,size0x40,32-bit. Marker4D4F5044,fault0,outputs_ok1,state1,wake_count0,command0. Physically checkTP23/TP20low (<0.1V) and TP6normal before commanding.

## Commands, exactly one per reset

Write ONE32bit word to SRAM0x20000020: **1 for PH0**, or **2 for PH1**. Never both within the same run. Command is intentionally retained, so readback should equal1 or2 and GUI verification should not race against automatic clearing. State/wake_count prevent retriggering, even if word rewritten. Invalid commands ignored/cleared. Do not run code from this RAM address or overwrite the status block.

Upon command: EN low, PH selected while EN low, nSLEEP high;5ms wake grace. If nFAULT high, EN becomes high, selected PH fixed, stage3 lasts20 seconds (until elapsed20005ms including wake). It then lowers EN, clears PH, lowers nSLEEP, state4done. Fault input low after grace aborts to state5 with EN/PH/nSLEEP low. No automatic retry; reset returns to asleep.

**Timing is SOFTWARE-TIMED, not an independent watchdog.** Stay in Hot plug and do not halt CPU. Start a phone timer with command and turn bench output off by25seconds regardless of software. For a second PH test, outputoff/USBoff, reconnectUSB and input, Hotplug baseline then other command. Do not connect motor between tests or afterward while this image remains available to command.

## RAM64byte status

| Address | Meaning |
|---|---|
|20000000|Magic4D4F5044 (different from previous55)|
|20000004|Uptime tick_ms|
|20000008|Fault0normal,1exception,2output mismatch,3nFAULTlow|
|2000000C|outputs_ok1 means expected software latch pattern, not physical voltage|
|20000010..1C|Preserved encoder diagnostic fields; harness absent|
|20000020|Command0initial,1or2latched|
|20000024|State1ready/asleep,2waking,3staticdrive,4done/asleep,5fault/asleep|
|20000028|Elapsed software test ms|
|2000002C|Current PB13/nFAULT input,1high|
|20000030|Wake count0initial,1after accepted command|
|20000034|Selected PH0or1|
|20000038|Actual software EN latch snapshot0or1|
|2000003C|Actual software PH latch snapshot0or1|

## Physical measurements during state3

Use DMM DC volts with black probe fixed toTP5/GND. Prepare probes with poweroff. Do not use motoroutput as grounded scope reference; all scope groundsTP5only.

| Test | TP23 | TP20/EN | TP21/PH | J5pin1 OUT1 | J5pin2 OUT2 |
|---|---|---|---|---|---|
|Command1 (PH0)|logic high|logic high|low|near0V|nearTP2,about12V|
|Command2 (PH1)|logic high|logic high|logic high|nearTP2,about12V|near0V|

Practical no-load low-output check <0.2V; high should be close to measured VM/TP2. Record numbers, not just"correct". TP22 should remain near logic rail and fault word0 during active state. Record current/CV; no winding load means small current increase expected. State4sleep makes outputs high-impedance, so do not expect state3 voltages after timeout.

Perform separate reset/command windows so DMM measurements are not rushed. If output voltage does not match, state5/fault, CC, supply collapse, overheating, immediately sourceoff and preserve available status. No motor/short/stall test. This stage does not qualify load current regulation, transient/thermal behavior or motor system.

Before connecting a motor in a later stage, replace this image with a separately reviewed bounded low-duty PWM motor image and verify no automatic movement after reset. User must secure motor/raise wheel and have a physical cutoff. Never use Nucleo/L298N bench binary on this board.

## Build / limited local validation

Rebuild`./build.ps1`. Cortex-M0+ GCC -Wall/-Wextra/-Werror build;1292flash bytes,64byteRAMstatus,128Kflash/36KRAM. HEX SHA256:C5868DEA3271D9677E0700BAD8693B5BD3F627156AD0E90FBF96A658217B409B. BIN SHA256:78F9796E90353D86BD5A89157F30A0EFEF26D7FB796DC26ED214FEC6B003EB27.

check_image.py validates HEX/BIN/stack/vector then runs compiled ARM with simple GPIO/MMIO models. Cases: boot asleep;commands1/2;stablecommandreadback;5ms grace;drive;20004/20005ms boundary;32-bit uptime rollover;no retrigger;invalidtoken;nFAULTfaultbefore/duringdrive;unexpectedoutputshutdown;exceptionshutdown. Checksright/pumpremainoff and PH set-before-EN. Not an electrical/timing/DRV8876 simulation or physical test.

Truth table source: https://www.ti.com/lit/ds/symlink/drv8876.pdf Table3: PMODEground PH/EN,EN1PH0->OUT1low/OUT2high,EN1PH1->OUT1high/OUT2low. No physicalwheel"forward"sign assigned.
