# Mopbot standalone WASD motor test

Separately flashable firmware for the custom STM32G071RB PCB. This replaces the application on the MCU; it does not change the main Mopbot application or tank-refill sources. Reflash their respective images to return to them.

This is an open-loop wheel-motor bench test, not autonomous driving. ToF, cliff sensors, IMU, battery sensing, current ADC measurements and encoder feedback are not initialized or required. The pump remains off: PA10 is held low and TIM1 channel 3 is disabled. PC8 wakes all three drivers, so the pump driver is awake but never receives a run command.

## Controls

| Key | Action |
|---|---|
| Space or X | Stop; acknowledge/unlock when bumpers and stop input have been released for 20 ms |
| W | Both wheels forward |
| A | Pivot left: left reverse, right forward |
| S | Both wheels reverse |
| D | Pivot right: left forward, right reverse |
| Q or Ctrl-C in the helper | Stop and exit |

Uppercase and lowercase WASD are accepted by the firmware. **S means reverse in this image, unlike the main firmware's S stop command. Use Space/X to stop.**

Boot is locked until Space or X is received with the stop inputs released. Either bumper, J17, an active driver fault after the 5 ms wake delay, or a UART error stops motion. All three driver fault signals are checked because their enable is shared. After a stop input is released or the fault condition is resolved, wait at least 500 ms without sending movement keys, then tap a different direction to retry. To retry the same interrupted direction, use Space first. Space/X takes priority over motion bytes received in the same polling batch. Use single keys without Enter.

A direction stays active until another direction, Space/X, or a stop condition. There is no command timeout. A disconnected serial cable or lost terminal connection can leave the motor command active. Keep the PCB power switch within reach during bench testing. The independent watchdog still resets the MCU if the control loop stops progressing.

A change of direction disables the outputs for 250 ms before the 5 ms driver wake period. These delays are fixed and do not measure wheel speed. Use Space and check the wheels before reversing during initial testing.

## Build

From the repository root, with CMake, Ninja and the STM32 Arm GNU tools on PATH:

```sh
cmake -S firmware/manual-drive -B firmware/manual-drive/build -G Ninja
cmake --build firmware/manual-drive/build
```

Outputs:

- `firmware/manual-drive/build/mopbot_manual.hex` - flash this with STM32CubeProgrammer/ST-LINK over SWD, verify, then reset.
- `mopbot_manual.elf` - executable with symbols.
- `mopbot_manual.bin` - raw image, flash base `0x08000000`.

Default wheel duty is **15% at 20 kHz**, capped at 30% by the build configuration. A stationary wheel at low duty does not establish a wiring or firmware failure. Check output, power and driver faults before selecting another duty. To rebuild with 20%:

```sh
cmake -S firmware/manual-drive -B firmware/manual-drive/build -G Ninja -DMOPBOT_DRIVE_DUTY_PERCENT=20
cmake --build firmware/manual-drive/build
```

The manual build defaults to left/J5 sign -1 and right/J6 sign +1, based on the observed reversed J5 wheel. With wheels lifted, confirm W would propel both wheels toward the front of the chassis. If a side is backward, power off and change that side's build sign, then rebuild and reflash. To apply the defaults to an existing build:

```sh
cmake -S firmware/manual-drive -B firmware/manual-drive/build -G Ninja -DMOPBOT_LEFT_FORWARD_SIGN=-1 -DMOPBOT_RIGHT_FORWARD_SIGN=1
cmake --build firmware/manual-drive/build
```

These signs change actual motor direction in this program, not encoder reporting. Values other than +1/-1 are rejected.

## UART connection and keyboard helper

Use a **3.3 V logic USB-to-UART adapter**, 115200 baud, 8N1, no flow control:

| Custom PCB J4 | Adapter |
|---|---|
| Pin 1 GND | GND |
| Pin 2 MCU TX / PD5 | RX |
| Pin 3 MCU RX / PD6 | TX |

Do not connect adapter VCC. Identify physical pin 1 from the PCB rather than guessing orientation. ST-LINK flashes/debugs the MCU; the UART adapter carries keyboard commands. A standalone ST-LINK/V2 is not the keyboard serial connection.

The included helper runs on macOS/Linux with Python 3's standard library; no pip packages are needed. Close other programs using the serial port. Find your USB UART port on macOS:

```sh
ls /dev/cu.*
```

Then substitute its actual name:

```sh
python3 firmware/manual-drive/drive.py /dev/cu.usbserial-YOUR_ADAPTER
```

Press Space, then tap WASD. One tap is enough to select a direction. Key release does not stop the wheels. Press Space or X before switching windows. The helper attempts to send X on normal exit, Ctrl-C, termination, hangup, or suspend. If that byte cannot reach the board, use the physical stop input or cut actuator power. The firmware prints READY, DRIVING, and stop/fault messages to the terminal.

## First physical test

1. Turn power off while wiring. Lift/support the robot so neither wheel can propel it. Keep hands, cables and loose objects clear of wheels. Use an appropriate current-limited actuator supply and an accessible power disconnect; the earlier 50 mA logic-only limit cannot run both motors.
2. Flash and verify this image, then reset with bumpers and J17 released. No wheel should start at boot.
3. Connect the helper, wait briefly, press Space and tap W. Confirm direction, then press Space and verify that the command stops. If a wheel is stuck or supply stays in CC, stop and investigate rather than repeatedly increasing power.
4. Test Space/X, each bumper, and J17. Confirm that a different direction works after the stop input is released and the keys have been idle for 500 ms.
5. With wheels stopped, check A, D and S separately. Confirm the pump stays off throughout.

No automatic obstacle or drop protection exists in this image. It does not validate closed-loop RPM, odometry, autonomous navigation or pump operation. Firmware build/software checks are separate from physical validation on the PCB.

## Pin allocation

| Signal | MCU pin |
|---|---|
| Left / right PWM | PA8 / PA9, TIM1 CH1/CH2 AF2 |
| Left / right PH direction | PD0 / PD1 |
| Shared driver enable | PC8 |
| Left / right / pump nFAULT | PB13 / PD4 / PD8 |
| Left / right bumper | PC2 / PC3, active low |
| J17 stop input | PD9, active low |
| Pump PWM held off | PA10 GPIO low; TIM1 CH3 disabled |
| UART TX / RX | PD5 / PD6, USART2 AF0 |

This is for the custom PCB pin map, not the Nucleo diagnostic UART map. It does not alter option bytes or debugger firmware.

## Verification

The standalone image builds for the custom PCB. Bench testing is needed to confirm the updated direction changes and fault recovery on the robot.
