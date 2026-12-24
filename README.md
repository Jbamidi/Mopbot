# Mopbot

**A small autonomous floor-mopping robot built around a custom STM32 controller board.**

![MCU](https://img.shields.io/badge/MCU-STM32G071RBT6-03234B) ![PCB](https://img.shields.io/badge/PCB-KiCad%2010-314CB0) ![Firmware](https://img.shields.io/badge/firmware-C-555555) ![CAD](https://img.shields.io/badge/CAD-Fusion%20360-F2740B)

Mopbot drives across a floor, wets it with a peristaltic pump, drags a mop pad behind it, and steers around obstacles using three time-of-flight distance sensors. We designed the circuit board, firmware and 3D-printed chassis for ECE 395 (Advanced Digital Projects Laboratory) at the University of Illinois Urbana-Champaign, Fall 2026.

![Side, front and rear views of the assembled Mopbot](docs/images/robot_views.jpg)

*Left to right: side view, front with the three distance sensors, and rear with the pump, water tank and mop pad.*

📄 **[Read the final report (PDF)](docs/report/Mopbot_ECE395_Final_Report.pdf)** for the full design, schematics, test results and lessons learned.

## Contents

- [How it works](#how-it-works)
- [Main controller board](#main-controller-board)
- [Firmware](#firmware)
- [Getting started](#getting-started)
- [Project status](#project-status)
- [Repository layout](#repository-layout)
- [Team](#team)

## How it works

![System block diagram](docs/images/system_diagram.png)

Pressing the start button runs the cleaning demo:

1. **Drive and mop.** The robot drives forward at 20% PWM. The pump runs only while the encoders show both wheels moving forward.
2. **Avoid obstacles.** When a distance sensor sees something within 450 mm, the robot stops and pivots away from the blocked side until the path is clear.
3. **Recover from a bump.** If a front bumper is hit, the robot stops, backs up for 3.5 seconds, pivots away and carries on.
4. **Stop on a fault.** A driver fault, a power fault or stale sensor data stops the wheels and pump. The fault must be cleared before the next run.

Pressing the start button again stops everything.

## Main controller board

![Assembled main board mounted in the robot](docs/images/main_board.jpg)

| Feature | Details |
|---|---|
| **Microcontroller** | STM32G071RBT6 (Cortex-M0+, 128 KB flash, 36 KB RAM) |
| **Board** | 140 × 80 mm, 2 layers, 166 footprints, 32 test points |
| **Power input** | 3S Li-ion or 12 V supply, with a 3 A fuse, reverse-polarity MOSFET and TVS clamp |
| **Logic supply** | LMR51430 buck converter, 3.394 V design target, 3.383 V measured |
| **Motor drivers** | 3 × DRV8876 (two wheels and the pump), 20 kHz PWM, hardware current limit |
| **Distance sensing** | 3 × VL53L0X time-of-flight sensors on one I²C bus |
| **Motion sensing** | BMI270 IMU, MMC5983MA magnetometer, 2 quadrature wheel encoders |
| **Other inputs** | 2 cliff sensor ports, 2 bumpers, start/stop button |
| **Debug** | SWD and UART headers |

<details>
<summary><b>PCB layout</b></summary>

![Top and bottom copper layers of the main board](docs/images/pcb_layout.png)

*Top copper (left) and bottom copper (right, mirrored).*

</details>

<details>
<summary><b>Connector pinout</b></summary>

| Ref | Function | Pins in order |
|---|---|---|
| J1 | Power input | VBAT+, GND |
| J2 | Main switch loop (both pins are on the positive side) | Fused VBAT, switched VBAT |
| J3 | SWD | VTref, SWDIO, GND, SWCLK, NRST |
| J4 | UART, 115200 8N1, 3.3 V logic | GND, TX, RX |
| J5 / J6 | Left / right wheel motor and encoder | OUT1, OUT2, GND, 3.3 V, encoder A, encoder B |
| J7 | Pump | OUT1, OUT2 |
| J8 / J9 / J12 | Left / center / right distance sensor | 3.3 V, GND, SDA, SCL, XSHUT, INT |
| J13 / J14 | Left / right cliff sensor | 3.3 V, GND, analog out, emitter enable |
| J15 / J16 / J17 | Left bumper / right bumper / start button | Signal, GND |

</details>

**Design files:** [KiCad project](PCB/main_stm_board) · [Gerbers and drill files](PCB/gerber_files/main_stm_board) · [Interactive BOM](PCB/main_stm_board/bom/ibom.html) (download and open in a browser) · [Design review](PCB/reviews/2026-10-20_main_board_review)

## Firmware

| Folder | What it does |
|---|---|
| [`firmware/mopbot`](firmware/mopbot) | Main robot firmware, including the cleaning demo and a UART command console |
| [`firmware/manual-drive`](firmware/manual-drive) | Drives the wheels from a keyboard (WASD) over UART |
| [`firmware/tank-refill`](firmware/tank-refill) | Runs the pump while a bumper is held, to fill the tank |
| [`firmware/tof_diag`](firmware/tof_diag) | Tests all three distance sensors |
| [`firmware/button_diag`](firmware/button_diag) | Tests the bumpers and start button |
| [`firmware/motor_sequence`](firmware/motor_sequence) | Runs both wheels forward, backward and spinning each way |
| [`firmware/pump_test`](firmware/pump_test) | Steps the pump through 30%, 60% and 100% duty |

Most other folders in [`firmware/`](firmware) hold small bare-metal programs that each test one part of the board. There are 23 board test programs in total, so each circuit could be checked on its own before everything ran together. `mopbot_app` is an earlier integrated version that the final robot doesn't use.

## Getting started

You need an ST-LINK programmer, a 3.3 V USB-to-UART adapter, a current-limited 12 V bench supply, [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html), and CMake, Ninja and the Arm GNU toolchain (`arm-none-eabi-gcc`) on your `PATH`.

**1. Build the main firmware**

```sh
git clone https://github.com/Jbamidi/Mopbot.git
cd Mopbot/firmware/mopbot
cmake --preset Debug
cmake --build --preset Debug
```

This creates `build/Debug/mopbot.hex`.

**2. Flash it.** Connect the ST-LINK to J3, open the `.hex` file in STM32CubeProgrammer, then program, verify and reset.

**3. Check the serial output.** Connect the adapter's GND to J4 pin 1 and its RX to J4 pin 2, then open a terminal at 115200 baud, 8N1. A startup message appears after reset. To send commands, also connect the adapter's TX to J4 pin 3, then send `?` for the command list. Disconnect that wire again before running the cleaning demo, because noise on it can stop the robot.

> [!WARNING]
> Raise the wheels off the bench and limit the supply current for the first powered tests. The final robot has no working cliff detection, so keep it away from stairs and ledges.

The [bring-up guide](firmware/mopbot/docs/pcb-bringup.md) covers the full test sequence and every UART command.

## Project status

The robot is assembled, and the cleaning demo ran on it in our final lab session. It started from the button, turned away from obstacles and backed up after a bumper hit.

| Subsystem | Status |
|---|---|
| Power, microcontroller, UART | ✅ Working |
| Battery operation | ✅ Working |
| Distance sensors (all three together) | ✅ Working |
| Bumpers and start button | ✅ Working |
| Wheel motors and drivers | ✅ Working |
| Pump drive | ✅ Working |
| IMU | ✅ Responds and reads motion; not used for navigation |
| Right wheel encoder | ⚠️ Undercounted in reverse during bench tests |
| Cliff sensors | ⚠️ Passed bench tests, but not fitted to the final robot |
| Pump current sensing | ❌ Reads a constant value |
| Magnetometer | ❌ Stopped responding; disabled in firmware |

**Next steps:** fix the open hardware faults, refit the cliff sensors, and add a hardware emergency stop in the next board revision.

## Repository layout

```text
PCB/           KiCad projects, libraries, Gerbers and design reviews
firmware/      Robot firmware and single-subsystem test programs
mechanical/    Chassis CAD (Fusion 360 and STEP)
desktop/       PC dashboard prototype (not used with the final firmware)
protocol/      Message format for the dashboard prototype
docs/          Assembly, bring-up and manufacturing notes
procurement/   Parts orders and BOM audits
```

<details>
<summary><b>Chassis CAD preview</b></summary>

![Fusion 360 model of the Mopbot chassis](docs/images/chassis_cad.png)

The chassis is 3D printed in PLA. Open the [STEP assembly](mechanical/fusion/2026-11-12_v004_PLA_bumper/exports/Mopbot_PLA_v004_assembly.step) in any CAD program, or the [Fusion 360 file](mechanical/fusion/2026-11-12_v004_PLA_bumper/exports/Mopbot_SIMPLE_v004_02_VERIFIED.f3d) to edit it.

</details>

## Team

- **Jashwanth Bamidi** ([@Jbamidi](https://github.com/Jbamidi)): main controller board, assembly and bring-up, board test firmware
- **[@aryagarwal0](https://github.com/aryagarwal0)**: robot application firmware, including the cleaning demo

Third-party code keeps its own license: ST HAL and CMSIS, the ST and Pololu VL53L0X drivers, and Bosch's BMI270 driver.
