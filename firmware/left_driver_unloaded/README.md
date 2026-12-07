# U5 unloaded wake/brake test — 7 November 2026

This image is for the Mopbot custom STM32G071RBT6 board. It deliberately wakes U5 only after a RAM command, holds all PWM and direction outputs LOW, and returns to sleep after a 60-second SOFTWARE-TIMED window. No motor-driving/PWM command exists in this image. U6/U7 are confirmed absent by user. Shared PC8 still controls all three driver footprints. J5 MUST be unplugged, along with pump/other loads, before programming or commanding this test.

Status: built and tested locally with a limited compiled-ARM/MMIO emulator harness; NOT yet flashed or electrically tested. Original outputs-off and encoder-only sources/binaries preserved. No CAD/Git/order changes.

## Physical setup and baseline gate

1. Turn bench output off, unplug probe USB, and unplug J5 motor/encoder harness completely. No battery, pump, other motors or sensors. Retain3A fuse and secured J2 switch-loop jumper. U1/L1 remain installed; NEVER inject external3.3V.
2. Working second ST-LINK only: GND/J3-3, VAPP sense/J3-1, SWDIO/J3-2, SWCLK/J3-4; optional NRST/J3-5. Probe power outputs disconnected. Power from J1,12.0V/50mA initial limit. Stop sustained CC, voltage collapse, TP6>3.50V, odor or unexpected heating; do not raise current limit blindly.
3. CubeProgrammerNormal/SoftwareReset/SWD100kHz/AP0. Program build/mopbot_driver_unloaded.hex with Verify and Run enabled. No option-byte/protection changes; no full chip erase command. HEX carries address0x08000000.
4. Disconnect GUI, reconnect Hot plug (not Normal). Read0x20000000,size0x40,width32bit. Verify marker/state/fault/output values below. Check physical TP23<0.1V and TP20<0.1V versus TP5 and record resting supply current before command. No automatic wake occurs on boot or successful flashing.

## RAM status — exactly 64 bytes

| Address | Meaning / initial expectation |
|---|---|
|0x20000000|Magic4D4F5055 identifies this image|
|0x20000004|Uptime ticks, approximately ms while CPU runs|
|0x20000008|Software fault0;1exception,2output latch mismatch,3driver nFAULT low after wake grace|
|0x2000000C|Output-state latch check1; allows PC8 high only in active test state, no PWM/DIR highs|
|0x20000010|Encoder count (no harness attached)|
|0x20000014|Encoder AB bits|
|0x20000018|Observed encoder count changes, not exact edge count|
|0x2000001C|TIM2CR1 snapshot|
|0x20000020|Command0; deliberate32bit write57414B45 starts wake once|
|0x20000024|State1=ready/asleep,2=waking,3=awake/brake,4=finished/asleep,5=fault/asleep|
|0x20000028|Elapsed test ms (hex display); updates during active window|
|0x2000002C|Actual PB13/nFAULT input:1 high,0 low|
|0x20000030|Wake count0 before command,1 after accepted command; no second wake without reset|
|0x20000034..3C|Reserved0|

Supply active and pullup installed should give nFAULT_high1 in ready state; read/record, not a guarantee of driver function. Boot decoder keeps all motor/pump control outputs low and common nSLEEP low. GPIO check is software latch-only; physical voltage checks remain necessary.

## Deliberate wake gate (after baseline reported correct)

**GUI verification caveat observed7November:** CubeProgrammer may show "Memory edition verification failed" because the running firmware clears this command before GUI readback. This does not establish whether wake happened: do NOT immediately reissue. Check full status/state and wake_count within the test window; physical power cutoff remains60seconds. State3 awake,4 finished,5 fault; wake_count1 indicates accepted command. No driver result established by this error alone. If cutoff time elapsed, power off first and report available evidence before another trial.

Do not issue command with motor attached. Keep Hot plug so CPU continues execution. In Device memory's write/edit function, write exactly ONE32bit word0x57414B45 to SRAM0x20000020. Do NOT overwrite whole status block or edit peripheral registers; do not choose Run at this RAM address. Command consumed immediately back to0, so readback of command0 is expected. If GUI editing unclear, stop and show screenshot rather than trying arbitrary download/run commands.

Firmware raises PC8, waits5ms before inspecting nFAULT, and latches fault/sleep if nFAULT low; no automatic retries. Normal awake state3, fault0, nfault_high1, wake_count1. Within60software seconds state4, PC8low; token cannot retrigger until reset/powercycle. A reset restarts asleep with command0.

IMPORTANT: timeout uses polled SysTick, NOT an independent watchdog. Debugger halt or a CPU hang can delay it. Stay in Hot plug, do not halt core, and turn bench output off at60seconds yourself regardless of displayed state, or sooner on abnormalities. This limitation is acceptable only for this NO-LOAD wake/brake check, not motor-motion firmware.

## Expected measurements during state3

Use clipped/fixed probes and source OFF before positioning near IC/cap pads. For several measurements, use separate power cycles/wake windows rather than rushing or moving probes between closely spaced live pads. All scope ground clips attach TP5 ONLY.

| Measurement | Connections | Expected |
|---|---|---|
|Input VM|DMMblackTP5,redTP2|Near12V|
|Logic rail|blackTP5,redTP6|Near3.3-3.4V|
|nSLEEP|blackTP5,redTP23|Nearlogic rail while awake; <0.1V before/after|
|PWM/EN|blackTP5,redTP20|<0.1V throughout|
|nFAULT|blackTP5,redTP22|Nearlogic rail; low after5ms triggers sleep|
|OUT1|blackTP5,redJ5pin1|Near0V in awake brake state, practical<0.2V no load|
|OUT2|blackTP5,redJ5pin2|Near0V in awake brake state, practical<0.2V no load|
|VREF|blackTP5,redR16/R17junction|Nearhalf measuredlogic rail|
|Charge pump|FLOATING DMMblackTP2(VM),redC22pad1(VCP)|Roughly+5V typical above VM when awake; record actual. This is NOT5V to ground. Never put grounded scope clip onTP2.|

C22pad2 is VM, C22pad1 goesU5pin12VCP; identify by unpowered continuity first. Measuring across C22 with floating DMM measures VCP-VM. Do not short pad1 to pad2. Chargepump expecteddisabled in sleep; don't demand awake voltage outside state3. If uncertain of contact/pad identification, omit and ask for annotated photo before probing.

Input current should rise modestly at wake; TI typical device VM active current3mA,max7mA under24V characterization, not a complete12Vboard budget. Record actual resting/awake current and CV/CC; no universal current pass threshold beyond existing limit. No-load IPROPI not a winding-current calibration. No deliberate short/stall/reverse-input tests.

Report verification log, initial64byte status, awake status, TP23/20/22, VM/Vout, current, both outputs and chargepump if safely accessible, then after-test state4/TP23low. This stage checks wake/chargepump/brake only; it does NOT validate high-side drive, PWM, current limit, thermal performance or motor operation. Later unloaded drive-state test/raised wheel requires a separate reviewed image and explicit physical setup.

## Local validation / identity

Build with ./build.ps1.1180byteflashpayload,64bytefixedRAMstatus,36KRAM/128Kflashlinker. HEX SHA256:3E58AEAB476EE4F5AB3C562323B021527446E343A16EACD10F7C021B6121C24D. BIN SHA256:7343B025D503ABD3C41A43F3BA8A8D29A0F1C80EB91EEDEC73D6883AEFB23E12.

check_image.py validates HEXchecksums/BINidentity/flashbounds/stack/vector then executes compiled ARM instructions with Unicorn and simple MMIO models: starts asleep, invalid token ignored, deliberate wake,5ms fault grace, awake state,59999/60000ms timeout boundary, no retrigger, nFAULT shutdown, unexpected output-latch shutdown. Monitors all GPIO BSRR writes for no PWM/DIR set-high. These are software control-flow tests, not a physical/timing/DRV8876 model; no board test claimed. Test dependency installed locally under .local/reviews/driver_unloaded_testdeps, not global environment.

References: saved board netlist and firmware handoff; https://www.ti.com/lit/ds/symlink/drv8876.pdf (PH/EN braking, wake time, chargepump, fault handling); https://dev.st.com/stm32cube-docs/prog/2.23.0/en/docs/markup/CubeProg_UserManual/Main_window.html (Hot plug does not reset/halt).
