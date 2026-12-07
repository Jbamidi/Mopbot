# Mopbot board bring-up — starter prompt

Please continue our UIUC ECE395 Mopbot project with **physical main-board bring-up**. I have received my PCB and am preparing to test it as of 2 November 2026.

Start by reading:
- `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot/docs/Mopbot_Board_Bringup_Handoff_2026-11-02.md`
- `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot/docs/Mopbot_Running_Handoff.md`
- `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot/docs/Mopbot_Firmware_Handoff.md`
- `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot/PCB/reviews/2026-10-20_main_board_review/Mopbot_Main_PCB_Independent_Review_2026-10-20.md`

Workspace: `C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot`. The PCB has arrived, but whether it is bare, partly assembled, or fully populated has not been established. Neither successful power-up nor any review-recommended rework is confirmed.

First ask whether the board is populated, whether it has ever been powered, which parts/reworks are actually installed, and what power supply, meter, programmer, and scope I have. Then guide me through the appropriate first small batch of checks. Do not jump straight to battery power, motors, or flashing firmware.

Use the actual ordered-board artwork, latest active schematic, installed part markings, and measurements. The regulator is the later LMR51430 design, nominally around 3.39 V, not the old TPS54302 setup. Review the R6/R7 enable-divider recommendation, J1/J2/J7 connector orientation, C40 DNP status, and actual Q1 part before deciding changes. Recommendations in the independent review are not completed or automatically validated fixes. The current project settings have a verified regression; preserve them and compare with the fab-time backup rather than silently restoring or relaxing rules.

Proceed in stages: assembly/visual inspection and unpowered checks; current-limited logic power; SWD/reset and minimal outputs-off firmware; local sensors; unloaded drivers; one raised wheel; pump separately; integration later. For each batch give exact pads/test points and meter connections, expected results, stop conditions, and what readings to send back. Explain why, but keep the steps manageable. Do not begin with reverse-polarity or deliberate stall tests. A low startup current limit entering CC needs diagnosis, not an automatic increase.

I handle hardware; my friend handles full robot firmware. Do not flash the Nucleo/L298N bench binary on this board. Identify my actual programmer and verify the custom J3 mapping before connecting it. Keep actuator enable and PWM off until deliberate raised-wheel tests.

Keep the running handoff and bring-up log updated with actual readings, installed substitutions, reworks, firmware revision, pass/fail status, and next step. Preserve unknowns. Do not edit CAD, restore project files, commit/push, order parts, or contact anyone without my authorization. Keep old mechanical work separate from this task.

Begin with the assembly-state/equipment questions and the first appropriate inspection steps, rather than repeating the entire design review or giving every test at once.
