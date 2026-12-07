# Mopbot control desk

Double-click `DemoDashboard.cmd` to explore simulated readings without a robot. Double-click `StartDashboard.cmd` for hardware. Both open a local browser page at http://127.0.0.1:8765. Keep the launcher window open; Ctrl+C stops the server. Run `Setup.cmd` once if Python reports that `serial` is missing. Python 3.10+ and pyserial 3.5 are required; the launcher prefers this workstation's Python 3.13.

Choose the correct COM port and Connect. Connecting only monitors data. Enable live control, capture a floor reference and explicitly Start cleaning when the robot is ready. A physical start/pause press works with the same conditions. STOP, spacebar, leaving the browser page, a broken connection or expired heartbeat stops operation; there is no automatic restart. Keep the dashboard in the foreground during operation. Use one dashboard tab for control.

Cards show all three ToFs, both cliff channels, measured/target wheel speeds, encoders, PWM requests, indicative driver currents, battery, acceleration, gyro, magnetic field, switches, freshness and faults. Record saves CSV plus full JSONL locally under `logs/`. Tuning applies while stopped; Save/Load profile persists RAM settings to `profile.json` on the laptop. Loading sends a stop first and does not start motion. Inspect acknowledgements after setting changes.

Read the complete wiring and first-run procedure in `../../docs/Mopbot_Full_Firmware_and_Dashboard_2026-11-11.md`. Use a verified 3.3 V TX signal. Connect only GND/TX/RX; leave the adapter's VCC and DTR disconnected.

The server binds only to loopback; no cloud service is used. Browser lease is 500 ms, host heartbeat interval 200 ms, board heartbeat cutoff 750 ms. Closing/hiding/unfocusing the page withdraws permission. Unexpected process/USB failure relies on the board timeout. Driver sleep coasts the wheels; it does not isolate power.

Run checks: `python -m unittest discover -s tests -v` from this folder. `server.py --demo --no-browser` runs the simulated backend without opening a page; `--port 8766` selects a different local web port when needed.
