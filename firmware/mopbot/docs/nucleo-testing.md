# NUCLEO-G071RB USB-only firmware test

For external motor/sensor testing, use the separate [Nucleo hardware profile and wiring guide](nucleo-hardware-testing.md). This page describes the USB-only motor-locked profile.

Prepared 2026-11-08. This profile is separate from the custom-PCB application. Use only the bare Nucleo over USB for these initial checks.

## Target separation and output lock

CMake MOPBOT_BOARD defaults to CUSTOM_PCB. NucleoDebug selects NUCLEO_G071RB in its own build directory and emits mopbot_nucleo_g071rb.elf/.hex/.bin. LocalNucleoDebug adds the already-installed STM32CubeIDE compiler path through the ignored local presets file.

The Nucleo target links the real UART queues/interrupt handler, SysTick, watchdog, encoder calculations, PI calculations and command parser. It excludes PCB sensor initialization, robot/motor command dispatch and the real actuator driver. nucleo_motor_lock.c holds PA8/PA9/PA10, PD0/PD1 and PC8 low, disables TIM1 outputs, and rejects every arming/nonzero-output API. No motor or pump operation is available. This is a test profile, not a sensor-bypass mode for driving a robot.

PA2/PA3 are USART2 TX/RX via AF1 for the onboard ST-Link virtual COM port. PA5 controls LD4. Default VCP solder bridges are SB16/SB18 on and the LED bridge is SB22 on. Source: [ST UM2324](https://www.st.com/resource/en/user_manual/dm00452640.pdf). The custom-PCB target retains PD5/PD6 AF0.

Do not connect motors/drivers/pump or external circuitry during these initial checks. This profile does not produce diagnostic PWM waveforms. Scope-based PWM and physical encoder tests are later, explicitly wired stages.

## Build

From firmware/mopbot:

```sh
cmake --preset LocalNucleoDebug
cmake --build --preset LocalNucleoDebug
```

Portable preset with arm-none-eabi tools already on PATH:

```sh
cmake --preset NucleoDebug
cmake --build --preset NucleoDebug
```

Current local image: build/LocalNucleoDebug/mopbot_nucleo_g071rb.elf.
USB serial: 115200 baud, 8N1, no flow control.
Observed serial device this session: /dev/cu.usbmodem103; the name can change on reconnect.

For an interactive terminal on this Mac:

```sh
screen /dev/cu.usbmodem103 115200
```

Type ? for help or R for the on-device checks. Colon commands need Enter. Exit screen with Ctrl-A, then backslash, then confirm. Only one terminal/test process should own the serial port at a time.

Do not select this profile for a populated custom PCB. Do not regenerate CubeMX code without preserving the board-specific branches.

## Commands

| Command | Test |
|---|---|
| ? | Help/banner identifying the Nucleo-only profile |
| Q or T | Uptime, configured clock, maximum observed main-loop gap, watchdog reset reason, actuator lock and TIM1 compare values |
| L | Toggle LD4 manually and disable automatic blinking |
| B | Resume LED toggles every 500 ms |
| R | Nine on-device checks of the actual encoder/PI/parser modules and actuator-lock rejection; require FAIL_MASK=0x0 |
| U | Queue 16 numbered transmit lines (00..15), followed by TX DONE; exercises repeated software queue wraparound |
| :E hello + newline | Echo a complete multi-byte frame |
| :WD + newline | Deliberately stop normal watchdog refresh after allowing the warning to transmit; expect MCU reset, fresh boot banner, WD_RESET=1 |
| S | Cancel pending diagnostic activity and hold actuator outputs off |

Uppercase S is reserved as an urgent stop everywhere, including inside a text frame. Use lowercase text when testing echo.
Frames are bounded to 79 characters and time out after two seconds. RX errors discard until a newline. Diagnostics/logs still use finite queues.

For the watchdog test, keep the board bare and let it run without a debugger halting the CPU. It intentionally resets the target; no software-reset instruction is used for that command. A normal MCU reset/power cycle clears the saved watchdog reason on the next boot.

## Checks actually performed on the connected board

- ST-Link identified the board as NUCLEO-G071RB, target device ID 0x460, revision Y, 128 KiB flash. Reported target reference voltage: 3.23 V.
- Existing 128 KiB application flash was read into .local/nucleo/before-usb-test-20261108.bin before programming. This backs up application flash, not option bytes or debugger firmware.
- The Nucleo diagnostic ELF was programmed, verified successfully and reset.
- USB help and Q/T status responses succeeded.
- On-device R returned CORE CHECKS=9 FAIL_MASK=0x0.
- UART echo of :E hello_mopbot succeeded.
- Two observed millisecond comparisons: 0.712 s MCU vs about 0.709 s host, and 0.773 s MCU vs about 0.772 s host. This is a coarse scheduling/serial sanity check, not calibrated oscillator accuracy.
- Q reported LOCKED=1 ARMED=0 MOE=0 PWM=0,0,0. Physical output waveforms have not been probed.
- Both Nucleo and custom-PCB builds passed. Nucleo image uses 24328 bytes flash and 2520 bytes statically reserved RAM.
- Host sanitizer tests passed for the actual Nucleo diagnostic dispatcher and lock implementation with mocked registers.

## USB serial failure reproduced and resolved in this session

The ST-Link firmware was V2J31M21. After a multi-byte echo request, later host commands stopped reaching the target; U therefore returned no stream. This reproduced with both direct termios handling and pyserial. SWD reads showed the main loop and millisecond counter still advancing, an empty software TX queue and the UART receive/transmit enable acknowledgments set. Resetting only the target MCU did not restore communication; unplugging/reconnecting USB restored it, then the failure reproduced.

This is consistent with reported macOS/ST-Link virtual-COM failures, but is not proof of an identical root cause. An [ST support discussion](https://community.st.com/stm32-mcus-boards-and-hardware-tools-26/usb-uart-stability-issues-over-stlink-when-mass-storage-type-enabled-on-macos-6520) reports a newer ST-Link firmware resolving a similar issue. [STSW-LINK007](https://www.st.com/en/development-tools/stsw-link007.html) is ST's official updater.

The user explicitly approved updating the debugger firmware. ST's bundled STLinkUpgrade.jar completed successfully, and enumeration confirmed V2J48M35. The target MCU application image was not changed between the failing and passing serial runs.

After the upgrade, the complete hardware serial sequence passed:

- Help, Q/T, echo, and all nine on-device core checks.
- SysTick coarse comparison: 0.769 s MCU vs 0.767739 s host.
- All 16 U stream lines in exact sequence 00..15, then TX DONE.
- A rejected as a motor command.
- L and B LED-command acknowledgments, then S acknowledgment.
- :WD deliberately stopped refresh; the target reset and sent a fresh banner with UPTIME=5 ms and WD_RESET=1.
- Post-reset Q: UPTIME=894 ms, WD_RESET=1, LOCKED=1, ARMED=0, MOE=0, PWM=0,0,0.
- A further 50 variable-length full-duplex echo frames all matched, with no reproduced serial hang. Final Q again reported zero PWM and disabled outputs, with MAX_LOOP_GAP=1 ms.

This resolves the reproduced failure for the tested sequence; it is not a long-duration USB reliability qualification. The physical LED and output pins were not visually/probe-measured by the assistant; only software/register status and command acknowledgments were observed. The target is left running with automatic LED blinking enabled, and the serial port is released for user testing.

## Image identity

Nucleo BIN SHA-256:
f80fe42b5f6e35e66e5832f212eec68c1718f5d6a28257c08bb91f031d0af91c

The custom-PCB BIN remains byte-for-byte unchanged:
c4eaa68f1efed88e71a8d5febe268a98e71ac7ec12a64316f74f8c5e98946e5c

Temporary test scripts/binaries are deleted after the session, following the existing user preference. Teaching remains bookmarked at Encoders 6.
