# Mopbot pump test (v1)

Press START/PAUSE (J17) and the pump (U7, J7) runs at **30 %, 60 %, then 100 %** for 3 s each with 300 ms soft transitions, then stops and the driver sleeps (about 10 s). Pump current, VIN and nFAULT are printed every 200 ms over J4, with an average and peak per level.

PH is hardwired on U7, so the pump turns one way only. EN = PA10 (TIM1 CH3, 20 kHz), nFAULT = PD8 (TP44), IPROPI = R32 2.2 kΩ → R48 → PC5 (ADC ch18, TP45/TP46; about 2.2 mV per mA, an average over the PWM period), VIN = PB12 ×11. The shared nSLEEP PC8 also wakes the wheel drivers; their EN pins PA8/PA9 stay GPIO low the whole time.

**Stops at once** on START press, either bumper, nFAULT low, VIN below 10.5 V for 30 ms, pump current above 600 mA for 50 ms, ADC failure or CPU fault. Watchdog about 1 s. START ignored for 2 s after a stop. If the average current stays under 15 mA at 60 % or 100 %, it prints a WARNING (pump not connected or open wire) but keeps going.

## Use

1. Power off. Pump on **J7** (check the screw terminals are tight). **Wheel motors J5/J6 unplugged.** ToF, cliff unplugged; buttons connected.
2. Run it dry first, or with the tubing inlet in water and the outlet into a container. Keep water away from the board.
3. Bench supply 12.0 V, 0.5 A limit.
4. Flash `build/mopbot_pump_test.hex` with **Verify + Run**, double-click `OpenMonitor.cmd` (logs in `logs/pump_*.log`), power-cycle, check `ADC OK`, VIN about 12 V, nFAULT 1.
5. Press START.

```text
t=12.40s PUMP duty 60% | I 142 mA | nFAULT 1 | VIN 12.18V
    60% done: average I 140 mA, peak 190 mA, min VIN 12.15V
```

SWD fallback: 0x20000000 = 4D4F5050, 04 ms, 14 state, 18 level, 1C runs, 20 pump mA, 24 VIN mV, 28 last stop reason.

## Build

`build.ps1` compiles with warnings as errors and runs `check_image.py` against a modeled pump driver, ADC and buttons. Not a bench test.
