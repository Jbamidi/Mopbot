# PCB / firmware interface agreement

Both owners review this directory. `pin-map.csv` is a starter checklist, not a verified assignment. Never invent physical pins to unblock code. Keep logical signal names separate from MCU pin numbers.

For each signal record MCU pin, peripheral/alternate function, direction, voltage, active level, startup state, connector pin, and verification status. Add rows when the circuit settles. Verify all alternate functions simultaneously in the LQFP64 package and preserve SWD.

Also agree and record: clock/PWM settings, ADC conversion formulas and resistor values, encoder counting convention/signs, driver current limits, sensor addresses, connector pinouts, hardware stop/rearm behavior, and calibration constants. Proposed components remain proposals until verified. A hardware enable status must not imply firmware may override an open stop loop.
