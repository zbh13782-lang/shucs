# Six Fixed Save Slots Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace timestamp archives with exactly six visible slots named save1 through save6.

**Architecture:** Store DATA/SAVE1.PIX through SAVE6.PIX using the unchanged 264-byte native format. Both S and L open the same six-row picker in save/load mode, displaying empty/occupied/unavailable state. Save through an exclusive per-slot temporary file and backup/rollback, then mark the drawing saved only after commit.

**Tech Stack:** MASM 8086, existing DOS file API, Chinese bitmap UI, DOSBox-X tests.

## Global Constraints

- The UI always lists exactly six slots, in numerical order.
- S opens save mode; Enter on an occupied slot requires Y/N overwrite confirmation.
- L opens load mode; empty slots never discard work or prompt for discard.
- Navigation: Up/Down, 1-6, Home/End; Enter confirms, Esc returns.
- Overwrite authorization is one-shot and checked in the file backend too.
- Exclusive SAVE#.TMP prevents concurrent writers using the same temporary file; failures preserve the previous SAVE#.PIX.
- Keep SAVE#.BAK for recovery and attempt rollback when replacement fails.
- Do not modify or delete legacy ART.PIX or timestamp directories.
- Windows update archive contains no DATA files; full release starts with a sample in save1.

### Task 1: Slot backend

**Files:** src/STATE.INC, src/SAVES.INC, tests/SAVETEST.ASM, tests/FILETEST.ASM, tools/project.py.

**Interfaces:** SLOT_COUNT=6; selectedSave is zero-based. ScanSaves fills slotState with 0 empty, 1 occupied, 2 unavailable. GetSelectedSave builds selectedPath/temp/backup names. FileSave consumes overwriteAllowed and clears it on every result; returns CF and updates lastSavePath/dirty only on success.

- [x] Add failing tests for six independent slots, denied/confirmed replacement, partial-write failure, pre-existing temporary file, read-only target, rename rollback, and invalid indices.
- [x] Replace timestamp generation/enumeration with fixed slot paths and checked replacement.
- [x] Run file/slot suites and verify six native files plus unchanged legacy fixtures.

### Task 2: Save/load picker

**Files:** src/INPUT.INC, src/DRAW.INC, ui/zh-CN.json, generated font/UI includes, tests/UITEST.ASM.

**Interfaces:** pickerMode=1 save, 0 load; pendingAction=4 confirms overwrite. Load/save success status includes lowercase saveN. Empty load and cancel preserve current canvas and loaded-path state.

- [x] Test S opening a picker, selecting empty slots, cancellation/confirmation of overwrite, empty-load handling, six-slot bounds, and failed-load path preservation.
- [x] Draw six rows with save1..save6 names and state labels.
- [x] Validate native GUI save/load and dirty/overwrite confirmations.

### Task 3: Delivery

**Files:** README.md, windows/README.md, windows/UPDATE.md, tools/project.py packaging.

- [x] Update instructions and explicitly describe preservation/import of older files.
- [x] Obtain read-only review, fix material findings, and run all DOS suites.
- [x] Build full/update ZIPs; verify no DATA in update and packaged DOS build/run/preview.

## Verification

- `python3 tools/project.py test`: CORETEST, FILETEST, SAVETEST, UITEST all pass under MASM/DOSBox-X.
- Native GUI: six rows, overwrite cancel/confirm, independent save2, load restoration, empty save6, undo, and legacy preservation checked in a sandbox.
- Read-only review: no material actionable findings.
- Full/update ZIP integrity and source/executable parity verified; update contains no DATA files or Python.
- Extracted release: DOS BUILD.BAT, prebuilt RUN.BAT without mounted compiler, and PREVIEW.BAT passed. Two independent slots and exported pixels checked; sample and legacy artwork preserved.
- Evidence: `build/SLOTS-WINDOWS-VERIFY.TXT`. The host Windows CMD launcher was not run on a Windows machine.
