# Firmware walkthrough bookmark

Paused at user request on 2026-11-03 to finish PCB bring-up firmware.
Resume teaching at **Encoders 6: prepare the timer and its counter range** (repeat this subsection before advancing).

Teaching preferences:
- One logical subsection per response; wait for "ready" before advancing.
- Explain purpose, hardware effects, data flow, timing and failure cases; do not explain basic C syntax.
- Show exact current source chunks; code may have changed since earlier explanations.
- Explain each line within its logical chunk.
- Encoder model clarified: encoder_t holds configuration and previous count/time; new count/time enter encoder_update; results go to snapshot.left/right; history then advances.
- Current explanation paused before quadrature timer configuration.
- UART explanation covered TX ring buffer; subsequent bring-up changes now add interrupt-driven RX and reduce TX interrupt masking. Explain those differences when revisiting UART.

Implementation preferences:
- No new comments in our C code; preserve generated comments and third-party license/comments.
- No ternary expressions.
- Keep calls, conditions and pin assignments on one line.
- Run real regression tests, then delete temporary test code/binaries as previously requested.
- Do not restore the intentionally deleted firmware/README.md.txt.

Hardware supplied by user:
- STM32G071RBT6 custom PCB matches current repository schematic.
- Two Cytron SPG30E-GR131 encoders; configured 8384 counts/output revolution with x4 decoding.
- Pololu #1430 80x10 mm wheels, nominal radius 40 mm: https://www.pololu.com/product/1430
- Pololu #1083 hubs for 6 mm shafts: https://www.pololu.com/product/1083
- 3S battery; exact chemistry/model/BMS requirements not yet supplied.
- Track width still needed: centerline-to-centerline tire spacing across assembled robot.
- User plans soldering today and initial hardware testing tomorrow; no board has been flashed by the assistant.

See pcb-bringup.md for commands and gated test sequence. Autonomous cleaning remains disabled pending mechanical dimensions, hardware checks, and controller/sensor calibration.
