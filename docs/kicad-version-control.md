# KiCad 10 and Git

## Open the existing project

Use KiCad 10.0.x with its matching standard libraries; installed CLI version at setup was 10.0.6. Open `PCB/main_stm_board/main_stm_board.kicad_pro`. The repository lives two directories above it, at Mopbot/.git. The PCB folder must not have another active .git directory.

Close/reopen KiCad Project Manager if it was open during repository setup. In Preferences > Preferences > Version Control, enable Git integration if necessary. Project Manager should show the branch and changed-file icons. Right-click the project tree > Version Control > Commit Project to inspect and commit changes. That dialog can include changes elsewhere in the repository: select files deliberately. Push/Pull require a configured remote and authentication. Do not use Add Project to Version Control again.

Use a Git client or terminal for the whole project when working across firmware and docs. All clients use the same history. If Git actions fail, inspect `git status` from the root before retrying. Local History is an automatic recovery feature, not a substitute for team commits.

## Tracked files

Keep project (.kicad_pro), all schematics (.kicad_sch), board (.kicad_pcb), custom rules (.kicad_dru), library tables, custom symbols/footprints, worksheet/jobset files, and required custom models. KiCad 10 unpacked symbol and design-block libraries are also source files and are not excluded.

Ignore .kicad_prl, .history, backup folders, autosaves, locks, and fp-info-cache. Root .gitattributes normalizes design text to LF. It deliberately does not install a custom merge driver.

## Portable libraries

In Manage Symbol Libraries / Manage Footprint Libraries, add custom libraries to the **Project Specific Libraries** tab. From this project, use paths such as:

```text
${KIPRJMOD}/../libraries/symbols/Mopbot.kicad_sym
${KIPRJMOD}/../libraries/footprints/Mopbot.pretty
${KIPRJMOD}/../libraries/3dmodels/example.step
```

Those names describe future files; no empty/fake library has been registered. Commit the created library and the project's sym-lib-table or fp-lib-table together. Use the standard KiCad 10 library variables for installed standard libraries. Avoid C:/Users/... paths in active dependencies.

## Checks from PowerShell

Run from the repository root; outputs are ignored:

```powershell
$kicadCli = 'C:/Program Files/KiCad/10.0/bin/kicad-cli.exe'
New-Item -ItemType Directory -Force build/kicad | Out-Null
& $kicadCli sch erc --exit-code-violations -o build/kicad/erc.rpt PCB/main_stm_board/main_stm_board.kicad_sch
& $kicadCli pcb drc --exit-code-violations -o build/kicad/drc.rpt PCB/main_stm_board/main_stm_board.kicad_pcb
```

Resolve errors or document justified exceptions before release. These commands are not a substitute for pin/footprint, power, thermal, or mechanical review.

## Official reference

[KiCad 10 Project Manager: Git integration and file types](https://docs.kicad.org/10.0/en/kicad/kicad.html#_git_integration).
