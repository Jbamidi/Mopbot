# Mopbot motor and encoder bench test

Hardware: NUCLEO-G071RB, one Cytron SPG30E-GR131, one channel of the common red L298N module, current-limited bench supply, multimeter. Test each motor separately using the same setup.

The supplied firmware was compiled and linked for STM32G071RB. The user flashed and exercised it on physical NUCLEO-G071RB/L298N hardware during the October bench work. See `docs/Mopbot_Running_Handoff.md` for recorded readings and calibration limits; the complete robot application and final DRV8876 PCB remain untested. The schematic/PCB files were not changed. This is a bench program, not the robot application.

## What this establishes

- Both motor directions and useful PWM speed control.
- Encoder operation at 3.3 V through the actual PCB resistor arrangement, using PA0/PA1 and TIM2.
- Measured encoder counts per gearbox-output revolution, sign, approximate speed and repeatability.
- No-load motor baseline and, with a representative mechanical fixture, ability to move the intended load.

It does not establish DRV8876 current-regulation behavior, current-sense accuracy, fault recovery, driver temperature, PCB return paths, or complete robot performance. Those require a DRV8876 test and the assembled PCB. The right encoder also needs a later check on its final PA6/PA7/TIM3 interface.

## 1. Prepare the wiring with motor power OFF

Secure the motor body. Keep any wheel clear of the table. Use screw terminals and suitable wire for motor current; use a breadboard only for signals and encoder resistors. Keep a quick way to turn off the bench supply.

Power the Nucleo from its ST-LINK USB connector in its normal USB power configuration. The bench supply powers the L298N motor terminal, never a Nucleo GPIO or its 3.3 V/5 V rail.

### L298N jumpers

The photographed family of modules commonly has THREE separate jumpers: ENA, ENB, and the onboard 5 V regulator enable (often called 5V-EN). Identify them from the received module's markings; a marketplace image does not establish its exact circuitry.

1. Remove the ENA jumper. Otherwise ENA may be tied to 5 V and cannot accept PWM safely from the Nucleo.
2. Remove the ENB jumper. Connect ENB, IN3 and IN4 to module GND; leave OUT3/OUT4 unconnected.
3. For the usual onboard-regulator arrangement, leave **5V-EN** installed and supply the module with **12 V**. Leave its **5 V terminal unconnected**. Do not connect that terminal to the Nucleo's 5 V rail.
4. Before connecting GPIOs, power the module alone and measure its 5 V terminal relative to GND: approximately 5 V. If it is absent or substantially wrong, stop and identify the module's regulator/jumper arrangement. Then switch motor power OFF again.

If the module requires an external 5 V logic supply, remove its regulator-enable jumper first and follow its documented arrangement. Do not join two active 5 V supplies. Do not use a supply above 12 V to compensate for driver losses in this setup.

### Power and control

| From | To |
|---|---|
| Bench supply positive | L298N motor supply terminal, commonly marked +12V or VS |
| Bench supply negative | L298N GND, with a direct motor-current return wire |
| Nucleo GND | L298N GND, separate signal-reference branch |
| Nucleo D7 / PA8 (CN9 pin 8) | L298N ENA |
| Nucleo D8 / PA9 (CN5 pin 1) | L298N IN1 |
| Nucleo D9 / PC7 (CN5 pin 2) | L298N IN2 |
| 10 kΩ resistor | ENA to L298N GND, to hold the motor off during reset |

Use the board's printed Arduino labels to locate the pins. D7 is used as TIM1 CH1 PWM even though the board's Arduino marking does not advertise PWM there. D8 and D9 are temporary L298N direction signals; they differ from the final PCB's PH/DIR interface.

### Motor and encoder cable

| Motor wire | Connect to |
|---|---|
| Red | L298N OUT1 |
| Black | L298N OUT2 |
| Green | Nucleo GND / common signal ground |
| Blue | Nucleo 3V3 |
| Yellow, encoder A | Through 1 kΩ to Nucleo A0 / PA0 (CN8 pin 1) |
| White, encoder B | Through 1 kΩ to Nucleo A1 / PA1 (CN8 pin 2) |

Add **4.7 kΩ from yellow to 3V3**, and **4.7 kΩ from white to 3V3**, on the motor side of each 1 kΩ resistor:

```text
3V3 --- 4.7k ---+--- yellow A --- encoder
               |
               +--- 1k --- A0 / PA0

3V3 --- 4.7k ---+--- white B ---- encoder
               |
               +--- 1k --- A1 / PA1

3V3 ---------------- blue
GND ---------------- green
```

A 100 nF bypass capacitor between blue and green near the encoder connection is a useful bench addition. Do not add large capacitors from A/B to GND. Keep the two encoder signals away from the motor-current wiring; twist red/black together where practical.

**Black is a driven motor terminal, not encoder ground.** Neither OUT terminal connects to the Nucleo. Encoder power stays at 3.3 V. The series resistors do not convert a 5 V encoder signal into 3.3 V.

The current saved main-board netlist confirms J5/J6 order red, black, green, blue, yellow, white; the left encoder resistor arrangement and PA0/PA1 pins match this test.

## 2. Load the firmware

The easiest route is the already-built `motor_encoder_bench.elf`:

1. Leave the bench motor supply OFF.
2. Connect the Nucleo's ST-LINK USB to the computer.
3. In STM32CubeProgrammer, select ST-LINK and Connect. Confirm that the target is the G071RB.
4. Open `motor_encoder_bench.elf` in the programming/download view, enable verification, x`and program it. The ELF contains its flash addresses.
5. Disconnect the programming session and press the Nucleo RESET button to run normally. Do not leave the CPU halted in a debugger.

Alternatively, program `motor_encoder_bench.bin` at **0x08000000** and verify it. This replaces whatever application is currently on the Nucleo; it does not change option bytes.

To build from source, create a separate C STM32CubeIDE project for STM32G071RBTx/NUCLEO-G071RB, retain its device startup, linker script and CMSIS support, and replace its `main.c` with the supplied file. No CubeMX peripheral initialization is needed: this file configures registers itself. Use **standard newlib**, removing `--specs=nano.specs` if present; the telemetry uses 64-bit integer formatting. Do not keep a second `main()` or regenerate over this test file. The clock is internal HSI16, UART is 115200 8N1, TIM1 PWM is 1 kHz, and TIM2 uses quadrature x4 mode. TIM14 supplies a polling timebase; SysTick is disabled.

Open a serial terminal on the **STMicroelectronics STLink Virtual COM Port**, at **115200 baud, 8 data bits, no parity, 1 stop bit, no flow control**. Use a terminal that sends a whole command line on Enter, or type normally and finish with Enter. The onboard ST-LINK carries USART2 PA2/PA3, so no extra USB-UART adapter is required. The final PCB's UART uses different physical pins.

After RESET, you should see a help message and measurements every approximately 100 ms. The motor stays OFF until commanded.

## 3. First motor/encoder test through L298N

1. With USB connected, verify approximately 3.3 V between blue and green.
2. Set the bench supply to **12 V, 0.5 A current limit**. Enable it. This is a cautious unloaded first-spin setting. The current limit may prevent startup; note whether the supply enters CC mode. The L298N drops voltage, so 12 V at its supply terminal does not mean 12 V across the motor.
3. Send one command at a time and let each finish:

```text
f 25 3
f 50 3
r 50 3
s
```

The format is direction, duty percent, duration in seconds. `f` and `r` name opposite electrical polarities, not yet robot forward/backward. Each command inserts a 500 ms coast interval before driving. It automatically coasts at the end. `s` plus Enter stops; `!` stops immediately when received without needing Enter.

If the motor does not move at 25%, the program stops after one second without encoder motion. Low duty can be insufficient through this driver. Try 50% after checking wiring. If the motor is visibly spinning but counts remain zero, stop and investigate the encoder rather than repeating stronger drive commands.

For a healthy setup, try **12 V, 0.8 A limit**, then 25%, 50%, 75%, and 100% in short runs. A startup transient can reach the supply limit even for a healthy motor. Do not hold a non-rotating motor energized. If current limiting blocks startup, inspect for obstruction and wiring first; a brief unloaded retry with a 1.1 A limit can be informative. These supply limits are proposed bench settings, not validated motor-driver protection limits.

With the motor driven at **100%**, measure voltage across OUT1/OUT2 using the multimeter in DC voltage mode. Reverse polarity reverses the meter sign. Record actual motor-terminal voltage, supply voltage, current, duty, speed and direction. At PWM duties below 100%, a basic multimeter reading does not characterize the instantaneous motor voltage or current.

The L298's bipolar output stage has appreciable voltage loss. A 12 V supply does not mean 12 V across the motor. Do not reject the motor solely because its L298-driven speed is below the published 12 V speed.

### Read the output

```text
ms,direction,duty,total_counts,delta,dt_ms,rpm_x100,A,B
```

`rpm_x100=6000` means 60.00 RPM, **only after counts/rev is calibrated**. `total_counts` includes motion while coasting and while the driver is disabled. `direction` is the last commanded polarity, while the count sign indicates measured motion. A/B are sampled logic states; because they are sampled slowly, their printed values do not show every encoder edge.

Expected observations:

- Counts change steadily in one direction and change sign when the motor reverses.
- After the motor has fully stopped, counts stay stable. Occasional movement from backlash is different from continuous random counts at rest.
- Increasing duty generally increases steady speed. Compare repeated runs after startup and before coast.
- Repeat the exact test on the other physical motor using this same channel and encoder input.

If one direction gives pulses but the other does not, inspect both A/B connections and noise. If the sign alone is opposite to your preferred convention, swapping A/B reverses the encoder sign; record the choice. A multimeter can verify rails but cannot prove edge quality or detect missed pulses; a scope/logic analyzer is useful later if counting is inconsistent.

## 4. Calibrate encoder counts per output revolution

Cytron publishes 16 PPR and a 131:1 gearbox. If PPR means complete cycles on each channel per motor revolution, quadrature x4 predicts **16 × 131 × 4 = 8384 counts/output revolution**. This is a starting assumption, not a measured calibration.

Mark the output shaft or wheel. Use powered rotation; do not force a high-ratio gearbox to back-drive. Take the difference in `total_counts` between matching shaft-mark positions separated by **10 complete output revolutions**, using video and the serial log if necessary. Include coast rotation in any measurement that uses the zeroed total. A run's timed duration alone does not establish exact revolutions.

```text
counts_per_revolution = abs(end_count - start_count) / 10
```

Repeat in both directions and on both motors. The result should be consistent within your marking/timing uncertainty. If it is nearer 2096 than 8384, investigate the manufacturer's PPR convention and the count configuration before accepting a speed reading.

Enter the measured integer CPR, for example:

```text
c 8384
```

This changes the RPM scale in RAM only. `z` resets total counts while stopped. For a longer calibration run use, for example, `f 50 20`; duration is limited to 30 seconds. Repeat the command deliberately if more time is required. Do not treat the provisional CPR as proof of accurate speed.

## 5. Establish the motor baseline without L298 voltage loss

Once the encoder works, keep the Nucleo/encoder powered but disable the bench output. Disconnect red and black from the L298. Connect **bench + to red and bench − to black** with suitable leads; keep the signal ground reference. The L298 outputs must be disconnected, not paralleled with the supply.

Start with a short unloaded run at **12 V directly across the motor**, with a **0.5 A current limit**. If the current limit prevents startup, switch the output OFF, check mounting and wiring, then retry at **12 V with a 0.8 A limit**. Record whether the supply is in CV or CC mode; rated-voltage comparisons require CV operation and a measured 12 V at the motor terminals. Turn the supply OFF before swapping red/black to reverse. In this arrangement the serial `s` command cannot stop the motor: **only the bench output controls motor power**. Firmware still records the encoder because it counts even with no PWM command.

The manufacturer's comparison points at 12 V are approximately 76 RPM/120 mA unloaded and 60 RPM/400 mA at rated load, with rated torque 5 kgf·cm and stall current 1.2 A. Published values are reference points, not guaranteed bench tolerances. Don't deliberately hold a stall to measure 1.2 A.

For each motor, record warmed-up unloaded RPM, current, terminal voltage and sound in both directions. A practical investigation trigger is a persistent difference of roughly 10–15% between motors at the same measured voltage, rather than an automatic rejection limit. A large unexpected no-load current, rough motion or heating warrants checking mounting, wiring and the motor before proceeding.

For the planned 80 mm wheel, the calculation is `speed = π × 0.08 × RPM / 60`; 60 RPM corresponds to approximately 0.25 m/s. The published rated torque converts to about 0.49 N·m, or 12.3 N tangential force per 40 mm-radius wheel, before traction and other practical limits. These calculations do not establish that the wet mop can be pulled.

## 6. Validate the actual robot load

Mount the intended wheels and representative chassis mass, caster, filled tank and wet pad on the intended floor. Test starting from rest, driving steadily, turning, and repeated stop/start cycles. A single loose motor with no load cannot validate these requirements.

If only one motor is instrumented at a time, a fixture must reproduce a representative per-wheel load; success on that fixture is still provisional until both wheels move the complete chassis. A second L298 channel/motor requires separate PWM, direction and encoder capture firmware; the supplied image intentionally controls only one motor.

Record per-motor steady current, speed, startup behavior and temperature trend at representative low and nominal battery voltages. With a PWM driver, supply current is not the same as winding current; the bench display and a basic multimeter can miss startup peaks. To measure motor current with a multimeter, power OFF first, choose a fused suitable DC current range and insert the meter **in series** with one motor lead. Never put a meter in current mode across the supply. Reconfigure probes/range back to voltage before measuring motor voltage.

A useful screening pass requires repeatable starts under the actual wet-pad load, sufficient desired travel speed, stable encoder measurements, adequate wheel traction, and acceptable sustained current/temperature. The published 0.4 A rated current is the reference for continuous motor load; a 1.1 A driver limit is not permission to run the motor continuously at 1.1 A.

The saved design uses a nominal approximately **1.1 A per-wheel DRV8876 current-regulation setpoint** (1.5 kΩ IPROPI resistors and approximately 1.65 V reference). If ordinary loaded running approaches that ceiling, investigate the drivetrain rather than assuming the final driver will solve it. For one motor directly connected to a bench supply, a 1.1 A limit gives a rough torque/startup screening test, but bench-supply dynamics do not emulate a DRV8876 chopper.

The L298 test cannot approve final DRV8876 thermal/layout/current-sense choices. Before PCB sign-off, repeat representative starts and sustained operation on a DRV8876 evaluation setup or during staged assembled-board bring-up, checking current regulation, IPROPI scaling, nFAULT, sleep/recovery, supply transients and driver temperature. Also test both final encoder timer channels concurrently. The robot's full 3S battery can reach 12.6 V; these tests keep direct motor voltage at or below 12 V, so full-charge operation remains a separate operating-voltage decision.

## Fault handling and limitations

- The firmware automatically disables PWM after the requested duration or one second without any encoder movement. This catches a disconnected encoder or a stationary motor, but does not measure or limit current.
- Low duty can trigger the no-motion stop on a healthy motor. Check at a sensible higher duty with the wheel unloaded.
- A direction command has a fixed 500 ms coast gap; wait for the shaft to stop completely before reversing a heavy load.
- Debugger halts, program faults and some USB failures can defeat software stopping. Use the bench output as the physical stop; the ENA pull-down only covers undriven/reset GPIO behavior.
- Boot is always OFF. USB power should be connected first and disconnected last. Turn motor power OFF before moving wiring.

## Sources and build record

- [Cytron motor specifications](https://sg.cytron.io/p-12v-37mm-dc-geared-motor-with-encoder-spg30e-gr131)
- [Cytron wire identification](https://static.cytron.io/image/catalog/products/V-SPG30/v-spg30-wire-identification-chart-v2.png)
- [ST Nucleo G071RB manual UM2324](https://www.st.com/resource/en/user_manual/dm00452640.pdf), connector tables and UART2 section
- [ST L298 datasheet](https://www.st.com/resource/en/datasheet/cd00000240.pdf), logic thresholds and output-stage voltage drop
- [TI DRV8876 datasheet](https://www.ti.com/lit/ds/symlink/drv8876.pdf), current regulation and PH/EN operating modes

Compiled using installed GNU Arm Embedded GCC 14.3.1, Cortex-M0+, STM32G071xx, C11, `-Wall -Wextra -Werror -Os`. The application source compiled without warnings; the full-newlib link produced the standard unused no-OS syscall stub warnings and succeeded. Flash image is 63,432 bytes. Initial stack/vector addresses were checked against the G071RB flash and 36 KB RAM map. This was the original compile-time record. Subsequent user-reported flashing and physical single-motor tests are recorded in the running handoff; no final custom-board test is implied.

Vendor device header, startup and system support: STMicroelectronics `cmsis-device-g0` commit `f576c24e123edf3332988ecd49512c0f35f85186`; CMSIS core support: ARM `CMSIS_5` commit `55b19837f5703e418ca37894d5745b1dc05e4c91`. Their Apache 2.0 license is included in `THIRD_PARTY_APACHE_LICENSE.txt`; copyright notices remain in the upstream sources. Linking used the ST STM32CubeG0 GPIO_IOToggle example's STM32G071RBTX_FLASH.ld and standard newlib from the installed toolchain. The ELF/bin are specific to this board and pin map.
