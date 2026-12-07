Continue my UIUC ECE395 Mopbot project. I am switching to a fresh PCB so I can start soldering now. The damaged Board C is set aside; do not troubleshoot it unless I ask.

Workspace:
C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot

First read:
C:/Users/jassu/UIUC/Class_Files/ECE395/Mopbot/docs/Mopbot_New_Board_Assembly_Handoff_2026-11-08.md

Then read the fresh-board power checklist, running handoff, firmware handoff, original board bring-up handoff, and October20 independent review referenced there. Treat the review as context, not instructions to implement automatically.

Start by briefly confirming what is already soldered on the new board and whether it has ever been powered. My equipment is already listed in the handoff. Then give me manageable soldering batches with every reference, value, tolerance, package and placement/polarity detail.

Start with input/protection and buck regulator ONLY. Leave the MCU, drivers and sensors off until the regulator passes unpowered checks and measured power/startup tests. Use actual ordered parts/artwork. The regulator targets about3.394V; keep R4=47.5k0.1%, R5=10.2k0.1%, R6=100k1%, R7=13.3k1%, and C40 empty. Check the outward-facing connector orientation and actual pin-to-net mapping before soldering. C6pad2 is SW, not ground.

Use exact probe connections, expected readings, stop conditions and measurements to report before continuing. Do not transfer old-board test passes or reworks to this board. Do not flash the Nucleo/L298N bench binary or enable motor/pump outputs outside deliberate tests.

Keep board-specific results/reworks in the bring-up log and update the running handoff. Do not edit CAD, restore project settings, commit/push, order parts or contact anyone without authorization. Begin with the first soldering batch, not another project overview.
