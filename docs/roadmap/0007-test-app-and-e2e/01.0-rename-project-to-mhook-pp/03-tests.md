# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm the whole rename story's central constraint — the build and every
identifier are completely unaffected — holds across tasks 01 and 02
together, before milestone 0007's remaining stories build on top of the
renamed project.

## Files

No new files — this task is a verification pass over tasks 01-02's output.

## Functions and Classes

N/A.

## Tests

1. **Scope check:** `git diff --stat` across the whole repository after
   tasks 01-02 land shows changes only in `.md` files and comment-only
   hunks within source files — zero hunks touching a CMake target
   definition, a C/C++ identifier, a namespace, a macro, a file path, or
   an `#include` line.
2. **Build parity:** `cmake --build build` (the existing, unmodified
   invocation) succeeds with no new warnings or errors, and — since no
   code line changed, only comments — produces object code identical to a
   pre-story build for every target (`disasm`, `disasm-pp`, `mhook`,
   `mhook-test-app`), verifiable by comparing build-output hashes before
   and after.
3. **Symbol parity:** every public CMake target name and API symbol
   (`Mhook_SetHook`, `Mhook_Unhook`, `mhook::Hook`, `mhook::SetHook`,
   `disasm-pp`, etc.) is confirmed unchanged by this story.

## Success criteria

- [ ] `git diff --stat` for the full story shows zero changes to any
      `.c`/`.cpp`/`.h`/`.hpp`/`CMakeLists.txt` file outside comment-only
      line changes, individually verified.
- [ ] `cmake --build build` succeeds with no new warnings/errors
      introduced by this story, and produces identical object code to the
      pre-story build.
- [ ] Milestone `0007-test-app-and-e2e/status.md`'s row for Story 01.0 is
      updated to `✅ Complete` once both gates above pass.
