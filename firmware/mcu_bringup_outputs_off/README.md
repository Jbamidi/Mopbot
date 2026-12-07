# Mopbot MCU-only outputs-off test, 6 November 2026

**Hardware result update,6November2026:** user screenshots confirm sector0 erase, programming/verification success, application run, RAM marker4D4F5042, counter000106E4->00014356->0001624B, fault0 and outputs_ok1. Initial program/verify/execution PASS. Physical output voltages and complete power-cycle restart remain pending. The original preparation-state wording below is historical; the assistant did not operate the hardware.

For the custom STM32G071RBT6 LQFP64 board only. Not the Nucleo/L298N bench firmware. Newly created test, compiled/inspected locally but NOT yet hardware tested. User authorized preparing/programming this test; assistant has not accessed the probe or flashed hardware.

Use the MCU-only board (presumed Board C): U2, C9/C10/C11/C12, R8/C13, J3. U1/L1 absent for external logic injection. No motor, pump, battery, drivers or other loads required. External 3.30 V, 50 mA initial limit; stop on CC, voltage collapse, unexpected heat, write/verify failure. Preserve shared GND and correctly identified VAPP input, which resolved initial attach failures. Probe supply outputs remain disconnected. Do not transfer injection setup to a populated buck circuit.

## Image and behavior

Program `build/mopbot_outputs_off.hex`. HEX carries its flash address, 0x08000000. ELF/BIN also supplied, BIN requires that address manually. Flash payload676 bytes, status16 bytes at SRAM0x20000000, initial stack0x20009000. Build uses installed ARM GCC for Cortex-M0+, no HAL/libc. Reset HSI16, no external oscillator/PLL; SysTick polled, no interrupts. No UART or LED hardware needed. No flash/option-byte programming by the application itself.

PC8 common nSLEEP is the first GPIO made output-low. PA8/9/10 PWM and PD0/1 direction remain output-low. PC12 local sensor power and PC0/1 cliff enables low; PC9/10/11 ToF shutdown open-drain low. Output latches set low before configuring outputs. UCPD1/2_STROBE bits9/10 disable dead-battery functions. PA13/14 untouched; VREFBUF remains reset-disabled. Other sensor pins remain default. Reset-time GPIO analog/high-impedance behavior before code executes is NOT an active-low guarantee; test is restricted to MCU-only hardware. ODR self-check is not a physical pin-voltage/short test.

## Program/verify batch

1. Confirm MCU-only population,3.3 V rail and supply CV. Keep drivers absent, no loads.
2. CubeProgrammer: connect SWD100kHz, Normal, Software reset, matching successful prior connection.
3. Open Erasing & Programming (download-arrow icon). Browse to `build/mopbot_outputs_off.hex` in this folder.
4. Enable Verify after programming and Run after programming. Leave Skip flash erase UNCHECKED. No external loader, no full-chip erase command or option-byte edits needed.
5. Start programming. Expect both programming and verification success. On any error stop and preserve full log. Verification compares bytes to the file; successful read alone is insufficient.

## Execution check

After verified programming/run, Disconnect in GUI (keep board supply on), choose Hot plug connection mode and reconnect at100kHz. Hot plug avoids Normal mode's reset-and-halt behavior. Memory view: address0x20000000, size0x10,32-bit width; Read twice a few seconds apart.

| Address | Expected32-bit word |
|---|---|
| 0x20000000 | 4D4F5042 (initialization marker) |
| 0x20000004 | Increasing tick counter, roughly milliseconds at reset HSI16 |
| 0x20000008 | 00000000 (no software fault recorded) |
| 0x2000000C | 00000001 (selected output latches low) |

If counter stationary, don't assume hardware damage: Normal connection halts CPU; confirm Hot plug and Run, preserve screenshot. No safety outputs intentionally toggle.

While running, black DMM at TP5; red TP23 (common enable),TP20(left PWM),TP28(right PWM),TP35(pump PWM),TP17(sensor power enable): expect near0 V, practical check below0.1 V. Stop and report higher values; no driver population clearance from register status alone. TP6 remains~3.30 V. Avoid probing adjacent MCU leads live if test pads accessible.

After initial execution check, test restart: Disconnect GUI; turn board supply off then unplug probe USB, avoiding prolonged signal-only backpower. With supply off replug probe USB then enable board supply; reconnect in Hot plug after a few seconds. Read status twice again; marker/fault/output values should match and counter should advance. Compare new counter to a deliberately longer previous run or inspect shortly after startup; SRAM retention alone is not evidence of fresh execution. Report successful restart separately.

Report programming/verify log, two SRAM reads, rail/current and physical low readings. Stop before assembling a driver; choose next channel and motor-supply plan after this batch passes.

## Build and validation evidence

Rebuild with `./build.ps1`. Warning-free -Wall/-Wextra/-Werror build, linker assertion confirms status address/size and stack headroom. Inspected disassembly for GPIO output-latch-before-mode and memory-mapped register addresses; validated HEX checksums, contiguous payload equivalence to BIN, flash bounds, initial stack and Thumb reset vector. No simulation or physical execution claimed.

HEX SHA256: CB090141A95EDB02DE5E77AAFF05079BE193C96C212BB66E67B12C8A24D8D2D2

BIN SHA256: 223170B51A8DD5C12EBEBEEF6BDB0882A2DF3ADFF7FE25D9DA8603B2B7362A6B

Register reference: https://github.com/STMicroelectronics/cmsis-device-g0/blob/master/Include/stm32g071xx.h (downloaded6November2026 for inspection; no ST source linked). Board pin/TP mapping: docs/Mopbot_Firmware_Handoff.md and docs/Mopbot_Board_Bringup_Handoff_2026-11-02.md.

CubeProgrammer program/verify/run: https://dev.st.com/stm32cube-docs/prog/2.23.0/en/docs/markup/CubeProg_UserManual/Memory_programming_and_erasing.html . Hot plug behavior: https://dev.st.com/stm32cube-docs/prog/2.23.0/en/docs/markup/CubeProg_UserManual/Main_window.html .
