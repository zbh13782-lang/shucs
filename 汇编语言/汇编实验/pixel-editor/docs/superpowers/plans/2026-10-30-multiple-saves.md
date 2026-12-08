# Timestamped Saves Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Each S creates an independent timestamped drawing; L opens a keyboard-operated archive picker.

**Architecture:** Preserve the PXL1 native format. Store files as YYYYMMDD/HHMMSSNN.PIX, using DOS date/time and exclusive file creation. Enumerate date directories with separate DTAs and sort the newest 256 archive paths in memory. The existing editing canvas changes only after a selected file validates successfully.

**Tech Stack:** MASM 8086, DOS INT21h date/time, create-new, directory enumeration; existing embedded Chinese font and VGA renderer.

## Global Constraints

- Use DOS 8.3 names and no external runtime dependencies.
- S creates a new snapshot; same-second names increment NN from 00 through 99 and never overwrite.
- Failed writes delete only the newly created incomplete file; previous drawings remain readable.
- Keep the 264-byte PXL1 format and include legacy ART.PIX in the picker.
- L opens a newest-first list; Up/Down/PgUp/PgDn/Home/End navigate, Enter loads, Esc returns.
- Confirm discarding changes after selecting a file, with cancellation preserving the canvas.
- Picker shows up to 256 entries, retaining the legacy entry and newest timestamped entries; timestamps are displayed as YYYY-MM-DD HH:MM:SS #NN.
- Windows update archive contains no DATA directory.

### Task 1: New save semantics

**Files:** src/STATE.INC, src/FILES.INC, src/SAVES.INC, tests/FILETEST.ASM.

**Interfaces:** FileSave returns CF and updates lastSavePath/activeFile only on success. BuildSavePath consumes stampYear/month/day/hour/minute/second and emits candidatePath. FormatSaveLabel consumes DS:SI path and writes an ASCIIZ label at ES:DI. Existing FileLoad consumes activeFile.

- [x] Add fixed DOS-clock test hooks. Verify two same-second saves are distinct, first pixels remain intact, and failed third-file writes preserve both files and dirty state.
- [x] Implement exclusive creation with AH=5Bh, checked writes/closes, and cleanup of only the failed new file.
- [x] Verify exact path and label formatting and the existing malformed-input checks.

### Task 2: Archive catalog

**Files:** src/SAVES.INC, src/STATE.INC, tests/FILETEST.ASM, tools/project.py.

**Interfaces:** ScanSaves fills saveEntries (22 bytes each) and saveCount; restores the caller's DTA. InsertSave retains the newest MAX_SAVES=256 entries. GetSelectedSave copies a selected path without changing drawing data.

- [x] Seed archives across multiple dates plus legacy and invalid names.
- [x] Verify descending order, legacy compatibility, DTA restoration, and bounded sorted insertion.
- [x] Implement nested searches with separate directory/file DTAs and exclusive filtering of timestamp names.

### Task 3: Picker and Chinese messages

**Files:** src/INPUT.INC, src/DRAW.INC, ui/zh-CN.json, generated src/UIDATA.INC and FONT.INC, tests/UITEST.ASM.

**Interfaces:** pickerOpen selects the screen; selectedSave selects an entry. OpenSavePicker refreshes files. HandlePickerKey never paints. Enter confirms only when dirty, FileLoad validates before committing, and Esc returns without changing the canvas.

- [x] Adapt keyboard tests for picker open/cancel/select and pending confirmation.
- [x] Render eight archive rows, a selection highlight, page navigation, count, status, and empty/error states.
- [x] Show full save timestamps on success and preserve the existing main editor layout.

### Task 4: Delivery and verification

**Files:** README.md, windows/README.md, windows/UPDATE.md, tools/project.py packaging.

- [x] Run all DOS harnesses and native UI save/load tests.
- [x] Obtain independent read-only review and fix material issues.
- [x] Build Windows full/update packages, verify the update excludes DATA and contains every changed assembly include.
- [x] Validate packaged DOS build/run and document the 256-entry list/100 saves-per-second limits.

## Verification evidence

- CORETEST, FILETEST, SAVETEST, UITEST pass in DOSBox-X.
- Fixed-clock saves produce 16302500.PIX and 16302501.PIX without overwriting either drawing.
- Fault-injected write failure removes only the new incomplete snapshot; same-second exhaustion never overwrites an existing path.
- Cross-date and 300-entry catalogs retain the newest timestamps and a reachable legacy entry; DTA and buffer guard checks pass.
- Picker navigation, cancellation, invalid loads, and stable active-path preservation pass.
- Native UI saved two same-second versions and restored both distinct drawings.
- Independent review found no material issues; its internal path-aliasing observation was fixed with a separate loaded path and regression test.
- Windows full/update packages compile and run via DOS BAT; scripted BIOS input saved two versions, loaded/exported the older version, and ran the standalone preview.
- Update packages contain no DATA or Python files. Windows host CMD execution remains untested on a Windows host.
