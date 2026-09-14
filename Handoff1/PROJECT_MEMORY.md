# ECE395 local project continuity

Updated 2026-09-14. Local workspace note only; this does not update ChatGPT cloud project memory. Attach Mopping_Robot_V2_Handoff.md to a new conversation if this folder is not available there. Do not modify synced sources.

- Current focus: mopping robot V2 component/electrical revision before new enclosure CAD.
- Read `Mopping_Robot_V2_Handoff.md` first, then `Mopping_Robot_V2_Component_Revision.md`.
- User confirmed ANY STM32 is allowed, some off-board sensors are allowed, and NOTHING was ordered at this date. Do not repeat the old exact-L031 requirement.
- Main MCU, IMU, buck and drivers must be bare chips on the custom main PCB. Remove main-board evaluation/carrier modules and I/O expander.
- Proposed, not fully validated or individually user-approved: STM32G071RBT6; LSM6DSOXTR; three DRV8876PWPR; TPS54302DDCR for 3.3 V; two Cytron SPG30E-GR131 motors; HD-BK-SPG brackets; Pololu 1430 80 mm wheels and 1999 6 mm hubs; A165E-S-03U with proper hardware stop interface.
- Retain proposed remote sensors: three Pololu 2490 ToF and two 4201 cliff boards. Retained wet/power parts: Adafruit 1150 pump, DU-BRO 408 tank, Tenergy 31013 battery and 01281 charger. Full lists and links are in handoff.
- No V2 schematic, pin-map validation, PCB layout or mechanical CAD exists yet. Next: verify components/pin map, complete electrical design and initial PCB placement, freeze interfaces, then V2 CAD.
- V1 CAD exists under `cad_v1/`, with a separate V1 ZIP. Its module stack, motor mounts, wheel dimensions and placeholder PCB outline are superseded. Preserve it as history, not the current build.
- User prefers affordable parts from DigiKey/Amazon where practical; expects Prusa MK4 printing and approachable FreeCAD guidance. Appearance reference is in `handoff_assets/V2_appearance_reference.png`.
- Scope: passive-pad mopping, encoder/gyro lane coverage, bounded arena; no camera SLAM/docking/app/driven mop. Historical targets: >=80% accessible cells in 12 min, >=20 min runtime, dry electronics. Register-level C requirement is reported by old handoff; exact syllabus was not inspected.
- Known review points: no direct 3.3 V microload E-stop assumption; no 70 mm wheel with new 6 mm hub; 12.6 V full pack; driver thermal-pad/reflow needs; ToF XSHUT open-drain; test actual wet-pad drag and fit. Do not claim unperformed tests or a completed manufacturing BOM.
