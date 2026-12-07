# Mopbot motor sequence test (v2)

Press START/PAUSE (J17) and both wheels run **FORWARD, BACKWARD, RIGHT, LEFT**, then stop and the drivers sleep. Everything is printed over J4.

| Step | Left (U5, J5) | Right (U6, J6) |
|---|---|---|
| FORWARD | PH=0 | PH=1 |
| BACKWARD | PH=1 | PH=0 |
| RIGHT (spin) | PH=0 | PH=0 |
| LEFT (spin) | PH=1 | PH=1 |

**Left (J5) motor is reversed** (bench, 1 Dec 2026): left forward = PH low, and left encoder counts are negated so forward is positive on both. Same as `mopbot_app` defaults (`left_motor_sign` = `left_encoder_sign` = -1). Each step ramps 0 to 25 % duty in 300 ms, holds for 1.5 s, ramps down in 200 ms and brakes for 700 ms. The whole sequence takes about 11 s.

**Stops at once** (drivers asleep, wheels coast) on START press, either bumper, nFAULT low, VIN below 10.5 V for 30 ms, IPROPI above 700 mA for 50 ms, fewer than 20 encoder counts in 400 ms while holding (stall or encoder not working), ADC failure, or a CPU fault. A watchdog (about 1 s) resets the board, with motors asleep, if the program hangs. START is ignored for 2 s after a stop.

Pins: PWM PA8/PA9 (TIM1 20 kHz), PH PD0/PD1, shared nSLEEP PC8 (TP23; also wakes the pump driver, whose PA10 stays low), nFAULT PB13/PD4, IPROPI PA5/PC4 (R18/R46 1.5 kΩ, about 1 mV per mA, an average over the PWM period), VIN PB12 (×11), encoders TIM2 PA0/PA1 and TIM3 PA6/PA7.

## Use

1. Power off. **Wheels off the ground** (robot on a block). J5 and J6 motor/encoder harnesses plugged in. Pump, ToF, cliff unplugged. J15/J16/J17 buttons connected.
2. Bench supply 12.0 V, current limit 0.5 A. If it goes into CC, the VIN check should stop the run; report it, and don't raise the limit blindly.
3. Flash `build/mopbot_motor_sequence.hex` with **Verify + Run**, then double-click `OpenMonitor.cmd` (log in `logs/motors_*.log`).
4. Power-cycle. Check `ADC OK`, VIN about 12 V, nFAULT L1 R1, buttons all 1.
5. Press START. Keep a hand near the supply output button.

## Output

```text
t=5.10s FORWARD hold duty 25% | L enc +1234 (+2400/s) I 85mA nF1 | R enc -1190 (-2380/s) I 80mA nF1 | VIN 11.94V
    FORWARD done: LEFT +3600 counts, RIGHT -3550 counts | peak I L 120 R 110 mA | min VIN 11.80V
```

Encoder signs are informative only: whether + means "wheel forward" is set by the encoder wiring. Watch which way each wheel actually turns.

SWD fallback: 0x20000000 = 4D4F534D, 04 ms, 14 state, 18 step, 1C runs, 20/24 left/right counts, 28 VIN mV, 2C last stop reason.

## Build

`build.ps1` compiles with warnings as errors and runs `check_image.py` against modeled drivers, encoders, ADC and buttons (order, directions, 25 % cap, ramps, all stop paths, watchdog refresh). Not a bench test.
