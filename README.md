# Mopbot

UIUC ECE395 autonomous mopping robot: custom PCB, STM32 firmware, mechanical design, and project documentation.

## Start here

- PCB: open [main_stm_board.kicad_pro](PCB/main_stm_board/main_stm_board.kicad_pro) in **KiCad 10.0.x**. Setup verified with CLI version **10.0.6**.
- Firmware: [firmware/README.md](firmware/README.md).
- Team workflow: [CONTRIBUTING.md](CONTRIBUTING.md).
- KiCad version control: [docs/kicad-version-control.md](docs/kicad-version-control.md).
- PCB/firmware agreement: [docs/interfaces/README.md](docs/interfaces/README.md).
- Current project context: [V2 handoff](Handoff1/Mopping_Robot_V2_Handoff.md).

## Repository layout

```text
PCB/main_stm_board/  Existing KiCad project and child schematics
PCB/libraries/      Project-owned symbols, footprints, and 3D models
firmware/           MCU source project, drivers, application, and tests
docs/interfaces/    Shared pin map, connector definitions, hardware constants
docs/               Design notes, setup, decisions, and test records
mechanical/         New editable mechanical design sources
releases/           Reviewed manufacturing/firmware release records
Handoff1/           Historical handoff documents and V1 construction sources
```

One Git repository at the Mopbot root owns all active work. Do not initialize another repository inside PCB or firmware. KiCad's ignored `.history` backup repository is separate and may remain enabled.

## Current status

The existing schematic, board, project, and referenced `untitled.kicad_sch` are preserved. They are an unfinished design, not a validated circuit. No firmware toolchain has been selected or generated. The proposed MCU is STM32G071RBT6; physical pins and electrical constants remain unverified.

Firmware and PCB owners should agree on the interface files before assigning pins. Any STM32 is allowed; main electronics must use chips on the custom PCB, with remote sensor exceptions. Major V2 parts are proposals, not a released BOM.

## What Git excludes

Local KiCad settings, locks, automatic backups, firmware builds, and temporary exports are ignored. Historical ZIP deliveries, generated V1 output, and the roughly 426 MB V1 downloaded reference cache remain on the original machine but are not included in a clone. V1 regeneration may require downloading those references again; see its source documentation. Never interpret V1 geometry as validated V2 geometry.

Keep active custom libraries and required model files in `PCB/libraries/`. Do not put required active dependencies in an ignored cache. Release source versions using Git tags and record exact tool versions.

## Sharing

Private GitHub repository: [Jbamidi/Mopbot](https://github.com/Jbamidi/Mopbot). The local remote is `origin`. Invite your teammate through repository Settings > Collaborators, then they can clone the whole repository. See CONTRIBUTING for the branch workflow. No license is assigned by this setup; retain vendor license notices for any firmware or library code added later.
