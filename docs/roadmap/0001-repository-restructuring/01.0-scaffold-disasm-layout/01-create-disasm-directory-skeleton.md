# 01 - Create the disasm directory skeleton

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Create the empty directory skeleton for the new root-level `disasm` target — `disasm/src/` and `disasm/include/disasm/` — before any file content is migrated into it, so task 02 has a destination to write into and task 03's include rewrite has a stable set of paths to target.

## Files

- **Create** `disasm/src/` (empty directory, holds a `.gitkeep` placeholder only if the migration in task 02 does not land in the same commit; otherwise this directory is populated directly by task 02 and no placeholder is needed):
  ```
  disasm/
    src/            <- .c sources land here in task 02
    include/
      disasm/       <- public .h headers land here in task 02
  ```
- **Create** `disasm/include/disasm/` (empty directory, same rationale as above).

## Functions and Classes

N/A - this task is pure directory scaffolding; no source file is created or modified.

## Constraints

- Do not create `disasm/CMakeLists.txt` in this task — that belongs to task 02's end state once sources exist to glob, so the skeleton and the build file are introduced in a reviewable order (directories first, then content, then build wiring in the same migration task or immediately after).
- Do not move or copy any file in this task — this is scaffolding only, to keep the directory-creation diff separate from the file-migration diff for easier review.
- Directory names must be exactly `disasm/src` and `disasm/include/disasm` (not `disasm/source`, `disasm/inc`, or a flattened `disasm/disasm`) to match the target layout this milestone is restructuring toward.

## Success criteria

- [ ] `disasm/src/` exists as an empty directory (or tracked via `.gitkeep` if the repository's tooling does not track empty directories).
- [ ] `disasm/include/disasm/` exists as an empty directory (or tracked via `.gitkeep`).
- [ ] No file under `mhook/disasm-lib/` has been moved, deleted, or modified by this task.
