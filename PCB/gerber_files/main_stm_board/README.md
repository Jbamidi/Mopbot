# Mopbot main PCB manufacturing files

Verified 11 October 2026. All nine layer artworks and both drills match the latest saved main PCB; source hashes and ZIP hashes are in manufacturing_manifest.json.

- Mopbot_Main_Fab_2026-10-11.zip: nine Gerber layers, Gerber job file, separate PTH/NPTH Excellon drills. Twelve flat entries.
- Mopbot_Main_Stencil_2026-10-11.zip: top paste and board outline. Two flat entries. Stencil thickness is not selected by the ZIP.
- Reports, README, manifest and source CAD are outside upload archives.

The checked source has zero PCB errors/opens/schematic mismatches, one intentional C40 library-footprint warning, zero active ERC findings and two established exclusions. Nominal outline140×80 mm, two copper layers, saved1.6 mm thickness. C40: two copper/two mask/zero paste features. Drills:494 plated/four nonplated holes; four3.2 mm mounting holes.

## Next manual visual review

1. Open Gerber Viewer from the KiCad Project Manager. Load all nine Gerber files from this folder using Load Gerber Files. Do not load the report/manifest/README as layers.
2. Use Load Excellon Drill Files to load main_stm_board-PTH.drl and main_stm_board-NPTH.drl.
3. Show outline/top copper/both drills; confirm registration and four mounting holes. Repeat with bottom copper.
4. Show top mask with copper, then top paste separately. C40 at Gerber X72,Y−83 mm retains copper/mask but has no paste. Inspect MCU/sensor fine-pitch lands and retained driver windows. Bottom paste is empty.
5. Show top silkscreen/outline to confirm exported board identity. Existing clipped silk remains an accepted prototype compromise.

User visual review, final board finish/mask/stencil options and explicit order authorization remain pending. JLCPCB, two layers and1 oz copper were selected previously. Proposed100 µm stencil is not an order selection. Existing U5 thermal/footprint, C20 bypass and silk compromises remain; actual motor-startup, voltage/transient, solder-joint and thermal behavior require hardware testing. Daughterboards and exact battery/BMS/switch remain deferred. No order was placed.
