# 01 - Create the mhook directory skeleton

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Create the new `mhook/src/` and `mhook/include/mhook/` directories inside the existing `mhook/` root-level directory, so task 02 has a destination for the migrated `mhook.cpp`/`mhook.h` files. Note that `mhook/` already exists at repo root (it currently holds `disasm-lib/` and `mhook-lib/`); this task only adds the two new subdirectories alongside (or in place of) the old ones — it does not relocate the `mhook/` directory itself.

## Files

- **Create** `mhook/src/` (empty directory, destination for `mhook.cpp` in task 02):
  ```
  mhook/
    src/            <- mhook.cpp lands here in task 02
    include/
      mhook/        <- mhook.h lands here in task 02
    mhook-lib/      <- old location, emptied by end of this story
  ```
- **Create** `mhook/include/mhook/` (empty directory, destination for `mhook.h`).

## Functions and Classes

N/A - this task is pure directory scaffolding; no source file is created or modified.

## Constraints

- Do not move or modify `mhook/mhook-lib/mhook.cpp` or `mhook/mhook-lib/mhook.h` in this task — migration is task 02's responsibility, kept separate for a reviewable diff.
- Do not modify `mhook/CMakeLists.txt` in this task — the CMake rewrite happens in task 03, once the new include style is known.
- Directory names must be exactly `mhook/src` and `mhook/include/mhook` to match the target layout this milestone restructures toward.

## Success criteria

- [ ] `mhook/src/` exists as an empty directory (or tracked via `.gitkeep`).
- [ ] `mhook/include/mhook/` exists as an empty directory (or tracked via `.gitkeep`).
- [ ] `mhook/mhook-lib/mhook.cpp` and `mhook/mhook-lib/mhook.h` are untouched by this task.
