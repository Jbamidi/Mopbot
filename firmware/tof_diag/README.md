# Mopbot ToF diagnostic (v2)

v2 adds a startup check because v1 could freeze at its first timer wait after power-on. The `Boot:` and `Timer:` lines record the CPU state. `Using polled timer instead` means interrupts did not arrive and the fallback is running. v1 is in `archive_v1/`.

Tests the three VL53L0X modules on J8 (left), J9 (center) and J12 (right) and prints everything over J4. Replaces `tof_uart_bringup`. Motors, pump, cliff emitters and IMU power stay off and there are no commands.

## Use

1. Motors and pump unplugged, bench supply 12.0 V / 50 mA. **J4-1 to adapter GND, J4-2 to adapter RX**, nothing else. Change wires only with power off.
2. Flash `build/mopbot_tof_diag.hex` with CubeProgrammer, **Verify + Run**.
3. Double-click `OpenMonitor.cmd` (or run `monitor.sh` from Git Bash). It finds the FTDI adapter, reconnects by itself and saves each session in `logs/`. To force a port: `OpenMonitor.cmd COM6`.
4. Power-cycle or press SW1 and read the startup section.

## Output

```text
t=2.9s | LEFT 251mm avg 251 [249-253] sig 5.00 amb 0.03 n 24 err 0 drop 0 | CENTER NO_ACK | RIGHT XSHUT_STUCK_LOW
```

`avg [lo-hi]` covers valid samples since the last line (0.5 s). `sig`/`amb` are the return and ambient rates in MCPS. `n` is total samples, `err` I2C errors, `drop` lost-and-retried events. Failed sensors are retried, one about every 2 s, and the explanation repeats every 15 s.

| Word | Meaning |
|---|---|
| `XSHUT_STUCK_LOW` | Nothing answers and XSHUT does not rise. **Normal for an empty port** |
| `NO_ACK` | XSHUT rises but nothing answers. Check SDA, SCL, VIN, GND |
| `SDA_SCL_SWAPPED` | A VL53L0X returned ID EE with those two lines exchanged. Reliable per port only with one module plugged in |
| `ALREADY_AWAKE` | Something answers at 0x29 while shut down. XSHUT open or on the wrong pin |
| `XSHUT_STUCK_HIGH` | Reads high while driven low |
| `SCL_STUCK_LOW` / `SDA_STUCK_LOW` | Bus line held low |
| `BAD_ID` / `INIT_FAILED` | Answered with a wrong ID / failed during setup (step and register printed) |
| `LOST` | Was ranging, then stopped |
| `NO_TARGET_OR_WEAK`, `OUT_OF_RANGE`, `TOO_CLOSE`, `NOISY` | Sensor communicates, but this range is not valid |

Init steps: 1 driver init, 2 timing budget, 3 address assignment, 4 start ranging. `int_pin=1` hints that the INT wire and module 2.8 V are present; it is not a voltage measurement. The swap probe is skipped while another sensor is ranging.

If the UART is silent, read SWD RAM with Hot Plug: 0x20000000 = 4D4F5444, **0x20000004 = milliseconds (must advance)**, 08 = characters sent, 0C = TX timeouts, 10 = fault.

## Build

`build.ps1` compiles with warnings as errors and runs the compiled image against modeled hardware (`check_image.py`). That is not a bench test.
