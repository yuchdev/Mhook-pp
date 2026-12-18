# 02 - Configure warning level and /WX

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Enable `/W4 /WX` on MSVC (documented equivalent `-Wall -Wextra -Werror` for clang/MinGW) for all three targets, and fix any warning this surfaces with the minimal source change that preserves existing behavior. This turns "warning" into "build failure" project-wide, which is the quality gate milestones 0004-0007's rewrite work will build against.

## Files

- **Modify** `disasm/CMakeLists.txt`, `mhook/CMakeLists.txt`, `mhook-test-app/CMakeLists.txt`: add a generator-expression-guarded compile option block (identical in all three, or hoisted into a shared root-level `CMakeLists.txt` snippet if that reads cleaner — the per-target form is shown here for clarity):
  ```cmake
  if (MSVC)
    target_compile_options(${TARGET} PRIVATE /W4 /WX)
  else ()
    target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
  endif ()
  ```
- **Modify** (conditionally — only if `/W4 /WX` surfaces a real warning): any specific `.c`/`.cpp` file in `disasm/src/`, `mhook/src/`, or `mhook-test-app/src/` that needs a minimal fix. No such file is named here speculatively; this task's own build run is what will enumerate them, and each fix must be the smallest change that silences the warning without altering behavior (e.g. an explicit cast for a narrowing-conversion warning, not a logic rewrite).

## Functions and Classes

N/A - this task adds CMake compile-option flags; any resulting source fix is a minimal, behavior-preserving edit (e.g. a cast or an added `(void)` for an unused-parameter warning), not a new function or type.

## Constraints

- `/WX` / `-Werror` is added only after task 01's standard-raise is confirmed warning-free on its own, per the story's Key constraints — sequencing isolates cause from effect.
- Any source fix required to reach zero warnings must not change behavior — if a warning cannot be silenced without changing behavior (for example, a genuine latent bug `/W4` catches), stop and flag it for a separate decision rather than silently "fixing" program logic inside a toolchain-only milestone.
- `target_compile_options(... PRIVATE ...)` (not `PUBLIC`) is used for warning flags — reason: a consumer linking against `disasm` or `mhook` should not be forced to build under this project's own `/WX` policy for its own unrelated code.
- The disasm library's `disasm_x86_tables.h` (vendored opcode/operand data, per `CLAUDE.md`) is expected to be the most likely source of `/W4` noise (e.g. large aggregate-initializer warnings); if it requires a suppression, prefer a scoped `#pragma warning(push/pop)` around the include site or a `/wd` flag limited to that one file over a global suppression.

## Tests

Run `cmake --build build` for all three targets after enabling `/W4 /WX` (or `-Wall -Wextra -Werror`) and confirm the build succeeds with zero warnings reported for any first-party source file (vendored-table suppressions, if any, are documented inline with a comment explaining why). Re-run the full build a second time from a clean `build/` directory to confirm the gate is stable, not order-dependent.

## Success criteria

- [ ] `cmake --build build` for `disasm`, `mhook`, and `mhook-test-app` each complete with zero warnings and zero errors under `/W4 /WX` (MSVC) at minimum.
- [ ] Every source fix applied to reach zero warnings is accompanied by a one-line comment or commit message explaining which warning it silences and confirming no behavior change.
- [ ] Any suppression applied to vendored disasm-table code is scoped to that file only, not applied project-wide.
