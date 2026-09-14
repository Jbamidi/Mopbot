# Firmware

Owner: firmware teammate. Target baseline: STM32G071RBT6 (LQFP64), register-level C where required by the course.

Create the actual IDE/build project here when the toolchain is agreed. No generated startup, linker script, or working application is implied by this scaffold. Commit required source, startup/linker files, project metadata, configuration, and vendor license notices. Keep Debug/, Release/, build/, and IDE workspace state out of Git. Do not initialize another repository here.

Suggested logical modules: board configuration, peripheral drivers, motor control, sensor acquisition, safety state machine, navigation, and telemetry. Let the selected toolchain determine its folder structure rather than imposing an incompatible empty IDE project now.

Put physical pin assignments behind a board layer. Agree changes through ../docs/interfaces/. Encoder scaling, current conversion, battery divider, wheel spacing, and pump calibration remain TBD. Reserve TIM2/TIM3 encoder channels from the handoff, but validate actual pins before implementation. Boot disarmed and command pump/wheels off on faults.

First milestone: reproducible build, UART diagnostics, encoder reading, wheel control, sensor inputs, and pump interlocks. Pure calculations and state machines can be tested with simulated inputs before hardware exists.

When selecting the toolchain, record:

- IDE/compiler and version
- Device support package and version
- Build, flash, and test commands
- Debug probe and target clock configuration
- Board-interface revision implemented
