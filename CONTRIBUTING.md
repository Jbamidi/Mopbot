# Team workflow

## Ownership

- PCB owner: `PCB/` and electrical design notes.
- Firmware owner: `firmware/` and firmware test records.
- Both owners: `docs/interfaces/` before hardware/firmware assumptions change.
- Agree on one editor at a time for each schematic and for the board layout.

## Normal workflow

Run commands from the repository root. Before pulling or changing branches, save and close KiCad editors and commit your current work. Do not switch the board underneath an open editor.

```powershell
git status
git switch main
git pull --ff-only
git switch -c pcb/power-input
# Edit and save files, then inspect the changes.
git diff --stat
git diff
git add PCB docs/interfaces
git diff --cached --stat
git commit -m "pcb: add battery input circuit"
git push -u origin pcb/power-input
```

The firmware owner can use `firmware/uart-bringup` and stage `firmware` plus interface updates instead. Open a pull request on the host, review, then merge. Never commit credentials or absolute machine-specific dependency paths. Do not force-push shared main.

Firmware and PCB branches are short-lived work branches, not permanent separate products. Merge changes regularly. Commit dependent schematic/project/library changes together. For PCB changes, attach a screenshot or schematic PDF to the review when useful; text diffs alone are hard to assess.

If a KiCad file conflicts, stop and coordinate with its owner. Resolve deliberately using KiCad, then reopen and run the relevant checks. Do not blindly accept both sides or enable union merging.

## Remote setup (once a host/repository is chosen)

Create an empty repository on the chosen host, without an auto-generated README, license, or .gitignore. Use a private repository unless the team agrees otherwise. Replace the URL below with the actual URL:

```powershell
git remote add origin <repository-url>
git push -u origin main
```

Invite the teammate through the host. They clone the whole repository, then open `PCB/main_stm_board/main_stm_board.kicad_pro` or the firmware project inside the clone. Do not work from a downloaded ZIP or a shared synced working folder.

## Verification

For repository/document-only changes: check `git diff --check` and inspect the staged file list.

For circuit changes: run KiCad ERC; for layout changes: run DRC and compare schematic/PCB. Existing unfinished designs can contain violations; document them, never call a report a release approval merely because the tool ran.

For firmware changes: document the compiler/toolchain and build/test command in firmware/README.md, then run relevant checks. No firmware CI is enabled until a real build exists.

## Release

Record source commit/tag, tool versions, checks, known limitations, BOM, and manufacturing output in a release record. Use tags such as `pcb-v0.1` only after the team reviews that state. Normal generated files go in ignored build/output directories; approved deliverables go in a versioned release folder or host release assets. Check ignores before adding firmware binaries to Git; prefer host release assets for large binaries.
