# Mopbot tank refill firmware

This is a separately flashable program for the custom STM32G071RB Mopbot PCB. It shares the STM32 startup files, linker script, and headers with the main firmware and has its own application entry point and build.

Hold either bumper (J15 or J16) to run the pump on J7. Release both to stop it. A press must be stable for 20 ms. Both bumpers must be released at startup and after a stop before the next press. The firmware lets the driver wake for 5 ms with PWM off, then checks the fault signal before starting the pump. A driver fault prevents startup or stops the pump and requires a release and a fresh press to try again. The watchdog resets the MCU if the control loop stops progressing.

The pump runs at 50% PWM at 20 kHz by default. The Adafruit 1150 pump turned at this duty on the custom PCB during bench testing. Water flow was not tested. Route the inlet to the water source and the outlet to the tank. Watch the tank and release the bumper when it reaches the desired level. This program uses neither a tank level sensor nor a fill timer.

## Build and flash

From the repository root, with CMake, Ninja, and the STM32 Arm GNU toolchain on PATH:

```sh
cmake -S firmware/tank-refill -B firmware/tank-refill/build -G Ninja
cmake --build firmware/tank-refill/build
```

Open `firmware/tank-refill/build/mopbot_refill.hex` in STM32CubeProgrammer. Program through ST-LINK over SWD, verify, then reset. This temporarily replaces the main firmware on the MCU. To return to normal operation, reflash the main Mopbot HEX or ELF.

If the pump does not start, check its rated voltage and current before selecting a different duty. To rebuild with a verified duty, pass `-DMOPBOT_PUMP_DUTY_PERCENT=<percent>` to the first CMake command and run the second again. The setting accepts integers from 1 through 100. If an existing build directory still uses the old 30% setting, pass `-DMOPBOT_PUMP_DUTY_PERCENT=50` to update it.

## First bench check

- Before powering the board, verify the battery divider is in a safe state. If R2 is removed, leave R3 installed and confirm TP4 stays near 0 V with the PCB powered. If R2 is replaced with 100 kΩ, expect about 1.1 V at TP4 with a 12 V supply. This firmware does not sample battery voltage or pump current.
- Disconnect both wheel motor plugs for refill use. PC8 wakes all three drivers on this PCB, and the firmware holds the wheel PWM inputs low while pumping. See the [DRV8876 PH/EN truth table](https://www.ti.com/lit/ds/symlink/drv8876.pdf).
- With the pump disconnected, verify PA10 PWM on each bumper individually and verify that it stops on release. Also power cycle with a bumper held and verify that it requires a release and a fresh press.
- For the flow check, use a current-limited supply and prime the pump as required by its manufacturer. Confirm the hose flow direction and watch the tank while holding the bumper.
