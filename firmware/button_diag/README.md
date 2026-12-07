# Mopbot button diagnostic (v1)

Tests the left bumper (J15), right bumper (J16) and start/pause button (J17) together and prints every press and release over J4. Pressing a button starts nothing: motors, pump, cliff emitters, IMU power and ToF XSHUT stay low, and there are no commands. The older per-switch RAM tools (`switch_*_bringup`) are kept.

| Button | Header | Pin 1 (signal) | Pin 2 | MCU input |
|---|---|---|---|---|
| Left bumper | J15 | switch terminal | GND, other terminal | PC2 / U2-15 via R36 |
| Right bumper | J16 | switch terminal | GND, other terminal | PC3 / U2-16 via R37 |
| Start/pause | J17 | switch terminal | GND, other terminal | PD9 / U2-41 via R50, TP10 |

Each input has the board's 10 kΩ pull-up (R34/R35/R49) and 1 kΩ + 100 nF filter; internal pulls are off. Released = 1 (about TP6 voltage), pressed = 0. Pin 1 is never a supply pin.

## Use

1. Power off. Plug in the buttons; motors, pump, ToF and cliff modules unplugged. Bench supply 12.0 V / 50 mA. J4-1 to adapter GND, J4-2 to adapter RX.
2. Flash `build/mopbot_button_diag.hex` with CubeProgrammer, **Verify + Run**.
3. Double-click `OpenMonitor.cmd`. Logs go to `logs/buttons_*.log`.
4. Power-cycle, then press each button 3 times, about half a second each.

## Output

```text
t=1.020s LEFT bumper (J15) PRESSED   #1
t=1.270s LEFT bumper (J15) released  #1  held 250 ms
t=2.090s | LEFT up presses 1 releases 1 glitches 0 | RIGHT up ... | raw L1 R1 S1
```

| Message | Meaning |
|---|---|
| `PASS (3 clean press/release cycles)` | That button is done |
| `LOW - held, or pin 1 shorted to GND` at power-on | Held at startup, or a short. It isn't counted until it reads released |
| `GLITCH` | The input dipped for less than 20 ms. Loose wire/contact if you weren't touching it |
| `held for 10 s` | Stuck switch or pin 1 shorted to GND, if you aren't holding it |
| `<- X was pressed N ms ago` | Two inputs fell within 100 ms. Fine if you pressed both; otherwise crossed or shorted wires |
| `--- checklist ... NOT a restart ---` | Reprinted every 15 s. A real restart prints `Reset flags:` |

An unplugged switch also reads released, so a button that never shows `PRESSED` is open: check the cable, crimps and switch.

SWD fallback: 0x20000000 = 4D4F5442, 0x20000004 = milliseconds, 0x20000014 = raw bits (bit0 J15, bit1 J16, bit2 J17), 0x20000018/1C/20 = press counts.

## Build

`build.ps1` compiles with warnings as errors and runs `check_image.py`, which runs the compiled image against modeled GPIO with bounced presses, glitches, held/stuck inputs and a timer fallback. That is not a bench test.
