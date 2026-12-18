# 01 - Create the mhook-test-app skeleton

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Create the new root-level `mhook-test-app/` directory with `src/` and `include/mhook-test-app/` subdirectories, so task 02 has a destination for the migrated test-application source. The `include/` side starts empty since the test app has no public header today, but is scaffolded for layout consistency with `disasm/` and `mhook/`.

## Files

- **Create** `mhook-test-app/src/` (empty directory, destination for `mhook-test-application.cpp` in task 02):
  ```
  mhook-test-app/
    src/              <- mhook-test-application.cpp lands here in task 02
    include/
      mhook-test-app/ <- stays empty for this milestone; no public header exists today
  ```
- **Create** `mhook-test-app/include/mhook-test-app/` (empty directory, tracked via `.gitkeep` since nothing populates it in this milestone).

## Functions and Classes

N/A - this task is pure directory scaffolding; no source file is created or modified.

## Constraints

- Do not move or modify `test-application/mhook-test-application.cpp` or `test-application/CMakeLists.txt` in this task — migration is task 02's responsibility.
- `mhook-test-app/include/mhook-test-app/` is expected to remain empty through this milestone; do not invent a header file just to populate it — that would be scope creep into content the current test application doesn't have.
- Directory names must be exactly `mhook-test-app/src` and `mhook-test-app/include/mhook-test-app`.

## Success criteria

- [ ] `mhook-test-app/src/` exists as an empty directory.
- [ ] `mhook-test-app/include/mhook-test-app/` exists as an empty directory (tracked via `.gitkeep`).
- [ ] `test-application/mhook-test-application.cpp` and `test-application/CMakeLists.txt` are untouched by this task.
