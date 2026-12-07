# Mopbot integrated application

Compiled image: `build/mopbot_app.hex` (STM32G071RBT6, flash at 0x08000000).

Read `../../docs/Mopbot_Full_Firmware_and_Dashboard_2026-11-11.md` before using this image. Existing one-device diagnostic images remain separate and unchanged by this application.

Build on this Windows workstation with `./build.ps1`. It finds the installed CubeIDE ARM compiler, compiles with warnings as errors, exports HEX/BIN/ELF and runs `check_image.py`. Tests require Python 3.13 and Unicorn (the existing workspace copy under `.local/reviews/driver_unloaded_testdeps` is used when available; otherwise install `unicorn` into Python).

`src/platform.c` owns physical pins/timers/interrupts; `sensors.c` and `tof_bridge.cpp` initialize and sample the sensors; `control.c` owns motion, stops and faults; `config.c` owns range-checked RAM settings; `protocol.c` owns bounded CRC-framed UART telemetry/commands. `main.c` schedules them without an RTOS. `../../protocol/spec.json` is checked against compiled configuration defaults.

Source dependencies: unmodified Pololu VL53L0X code and MIT license in `vendor/`, plus Bosch's BMI270 configuration blob with its license and origin metadata. Local compatibility headers replace Arduino/Wire with the board's actual I2C2 implementation. No Arduino runtime or Nucleo/L298N pin map is used.

The image boots with all three drivers asleep and waits for an explicit start. Floor references initially equal zero and block motion until captured. Faults stop all actuators and require explicit recovery. The laptop heartbeat is mandatory even for physical-button operation.

Software checks execute the compiled ARM controller, pin setup, bus transfers, ADC extraction, encoder wrapping, CRC parsing and full sensor initialization against models. They do not establish real wiring, motor direction, noise tolerance, water delivery, braking distance or navigation performance. No flashing is performed by the build.
