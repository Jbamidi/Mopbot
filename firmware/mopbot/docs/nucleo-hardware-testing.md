# Nucleo with external Mopbot hardware

Prepared 2026-11-08. This is a separate profile for a NUCLEO-G071RB connected to external robot circuits. It runs the full existing restrained bring-up application, including real actuator outputs. It has been built and configuration-checked, but has not been flashed or physically validated with external hardware.

## Select the correct image

| Profile | Purpose | Image |
|---|---|---|
| LocalDebug / Debug | Custom PCB, original wiring | mopbot.elf |
| LocalNucleoDebug / NucleoDebug | Bare Nucleo USB checks, motor lock | mopbot_nucleo_g071rb.elf |
| LocalNucleoHardwareDebug / NucleoHardwareDebug | Nucleo plus external robot circuits, real motor driver | mopbot_nucleo_hardware.elf |

From firmware/mopbot on this Mac:

```sh
cmake --preset LocalNucleoHardwareDebug
cmake --build --preset LocalNucleoHardwareDebug
```

Portable equivalent: NucleoHardwareDebug with arm-none-eabi tools on PATH.
Image: build/LocalNucleoHardwareDebug/mopbot_nucleo_hardware.elf, with matching HEX and BIN.
Programming is a separate step. No image has been flashed as part of preparing this profile.

Expected startup banner:
```text
Mopbot Nucleo HARDWARE; REAL ACTUATORS; ? help; F readiness; DISARMED
```

The USB-only commands R, U, L/B LED control and :WD are not commands for this profile. Here L/B/U have robot meanings. Use ? and the PCB bring-up command guide.

## Board wiring changes

USB stays on the onboard ST-Link serial bridge, USART2 PA2/PA3 AF1, 115200 8N1. Do not attach cliff circuits or another UART transmitter to PA2/PA3. No external serial adapter is needed.

Only these robot signals move relative to the PCB:

| Signal | Custom PCB | Nucleo hardware profile |
|---|---|---|
| Left cliff analog | PA2 / ADC2 | PA4 / ADC4 |
| Right cliff analog | PA3 / ADC3 | PB0 / ADC8 |
| Left motor current sense | PA5 / ADC5 | PB1 / ADC9 |
| Pump driver nFAULT | PD8 | PB14 |
| Stop button, active low | PD9 | PB15 |

PA5 is left unused by this profile because the onboard LED loads that signal. PD8/PD9 are not used because SB29/SB30 can connect them to GND/VDD. The stop button is external: wire PB15 to GND through a normally open switch; firmware enables its internal pull-up. The onboard PC13 button is not mapped to stop.

Board pin choices are in Core/Inc/board_hardware.h. The original USB-only Nucleo macro is deliberately separate from the hardware-profile macro; the hardware build runs the real main-loop branch and links motor_output.c, not nucleo_motor_lock.c.

## Complete signal checklist

Names below are MCU signal names, not connector position numbers. Locate them using ST UM2324 Figure 17 for your MB1360 board revision; do not interpret the MCU package-pin numbers in Table 13 as header positions.

| External circuit signal | Nucleo MCU signal |
|---|---|
| Left encoder A / B | PA0 / PA1 |
| Right encoder A / B | PA6 / PA7 |
| Left motor PWM / direction | PA8 / PD0 |
| Right motor PWM / direction | PA9 / PD1 |
| Pump PWM | PA10 |
| Shared driver enable / nSLEEP | PC8 |
| Left / right / pump driver nFAULT | PB13 / PD4 / PB14 |
| Battery divider output | PB12 / ADC16 |
| Left / right / pump current-sense voltage | PB1 / PC4 / PC5 |
| Left / right cliff analog voltage | PA4 / PB0 |
| Left / right cliff emitter control circuit | PC0 / PC1 |
| Left / right bumper, active low | PC2 / PC3 |
| External stop button, active low | PB15 |
| ToF I2C2 SCL / SDA | PB10 / PB11 |
| ToF index 0 / 1 / 2 XSHUT | PC9 / PC10 / PC11 |
| BMI270 + MMC5983MA I2C1 SCL / SDA | PB8 / PB9 |
| Inertial supply-switch enable | PC12 |
| Inertial interrupt inputs, currently polled instead | PC6 / PC7 |

Use the actual repository circuit functions: GPIO outputs control drivers, emitter circuits and a supply switch. They do not supply motor/pump current or replace the sensor support circuits. Encoder channels require external pull-ups to 3.3 V. I2C buses and open-drain nFAULT/XSHUT lines require appropriate pull-ups and voltage compatibility. BMI270 is expected at 0x68, MMC5983MA at 0x30; three VL53L0X devices are individually enabled and assigned 0x30..0x32 on their separate bus.

Current monitoring assumes the existing DRV8876 IPROPI circuit: 10k sense resistors for wheels, 2.2k for pump. Battery monitoring assumes a 100k/10k divider. A different motor-driver module may need different mode wiring and current scaling; compare its schematic before connecting it. A generic driver with no compatible current outputs cannot satisfy this setup merely by changing pin names.

Keep ADC inputs between GND and VDDA, approximately 3.3 V. Never connect the 3S battery directly to an ADC pin or the Nucleo 3V3/5V pins. Use USB to power the Nucleo for this setup, a separate correctly rated actuator supply, and a common ground. Do not backfeed the Nucleo supply from external regulators. Check sensor/module supply requirements individually; PC12 must drive a suitable power switch, not power the sensors directly. Keep the default SWD jumpers installed. There is no need to modify solder bridges for this pin map; inspect any preexisting board modifications.

## Tomorrow's connection and test sequence

1. Keep all power disconnected while wiring. Identify headers from the board manual and check that bent header pins are separate and intact.
2. Start with actuator power off and motors/pump disconnected. Flash the hardware-profile ELF through the onboard ST-Link and verify the image. Connect USB serial, send ? and Q, and confirm the hardware-profile banner and disarmed state.
3. Connect encoder power/ground and A/B channels with the required pull-ups. Turn wheels by hand; use T and V to verify channel assignment, signs, count changes and RPM. No arming is required for this.
4. Connect the sensor and monitoring circuits in stages. W checks power feedback, H checks ToF/bumpers, J checks cliffs, N checks inertial data. Use I and Y for disarmed sensor retries. Mount cliffs over supported reference material at their intended height, send K and confirm calibration completed in J.
5. Verify F readiness and actual external circuit voltages before actuator power. Missing ToF, cliff calibration, current/power feedback or driver fault wiring blocks arming. Diagnostics are available with incomplete hardware; this profile does not bypass the gates.
6. Verify PWM and enable outputs with a scope before attaching loads. Startup/stop must leave enable low and PWM commanding zero. Then connect drivers and restrained wheel loads with current-limited actuator power. Follow the low-duty pulse and stop/fault tests in pcb-bringup.md. Begin with :P 5 0 200 after a separate successful A and at least 5 ms settling; do not begin with the legacy L command.
7. Confirm each stop/fault source before closed-loop tests. Tune speed control only after encoder direction and open-loop behavior are correct. Pump tests come last and require valid paired forward-motion feedback.

All three ToF sensors, calibrated cliffs, power feedback, released bumpers/button and cleared driver faults remain prerequisites for motor arming. Inertial diagnostics do not currently gate arming. Motor PWM remains capped at 30%, test requests at 1000 ms, and pump pulses at 500 ms with forward-motion checks. Stop handling, watchdog and latched faults are retained. This is the existing bench bring-up application, not complete autonomous cleaning.

See [PCB bring-up](pcb-bringup.md) for command syntax, limits, calibration and staged motor/pump checks. Substitute the Nucleo signal map above wherever the PCB guide names a moved pin. Its PD5/PD6 UART wiring does not apply here. See [USB-only Nucleo tests](nucleo-testing.md) for the earlier, separate diagnostic build.

## Verification performed during preparation

- All three local Debug profiles build successfully.
- Compiler-preprocessed pin/channel macros match both the original PCB and new Nucleo hardware maps.
- Both full-application profiles link the real motor, encoder, control, power and sensor sources and exclude nucleo_app.c / nucleo_motor_lock.c.
- Custom-PCB BIN remains byte-for-byte identical to the previously recorded image:
  c4eaa68f1efed88e71a8d5febe268a98e71ac7ec12a64316f74f8c5e98946e5c
- USB-only Nucleo BIN remains byte-for-byte identical:
  f80fe42b5f6e35e66e5832f212eec68c1718f5d6a28257c08bb91f031d0af91c
- New Nucleo hardware BIN SHA-256:
  2dd2c616465bdb44eeb36d45ee9ccc9e27fbc4b345490832c54a75f96755929a
- New image: 99172 bytes flash, 4896 bytes statically reserved RAM.
- No external-hardware runtime or waveform checks have been performed for this new profile. No test files were retained. No firmware was flashed, committed or pushed.

Sources: [ST Nucleo UM2324](https://www.st.com/resource/en/user_manual/dm00452640.pdf), especially sections 6.9, 6.14 and 7.3; [STM32G071 datasheet](https://www.st.com/resource/en/datasheet/stm32g071rb.pdf), pin/ADC mappings.
