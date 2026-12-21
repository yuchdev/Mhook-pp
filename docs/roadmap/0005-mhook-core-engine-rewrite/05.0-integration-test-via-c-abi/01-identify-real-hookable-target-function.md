# 01 - Identify a real, hookable target function

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Pick and justify the exact function this story's integration test will hook for real, and decide — documenting the reasoning either way — whether the test lands as new `.cpp` files inside the existing `mhook_tests` target or as its own standalone executable, mirroring `win32_api_teardown_test`'s isolation pattern from milestone 0003.

## Files

- No production or test code is written in this task. It produces a short written decision, recorded at the top of task 02's file (or in this file directly, whichever the implementing session finds clearer) covering:
  1. **Target function choice.** Either (a) a local, statically-linked, `__declspec(noinline)` test-only function (the same pattern the old milestone-0006 sketch used), or (b) a safe, well-known Windows API such as `Sleep`. Either is acceptable; the choice must be justified against the safety constraint below.
  2. **Test isolation choice.** Either (a) add the new test `.cpp` file(s) to the existing `mhook_tests` GoogleTest target, or (b) build a separate standalone executable (registered with CTest via a plain `add_test`, the same mechanism `win32_api_teardown_test` already uses), chosen because installing and removing a *real* Win32 hook in the same process as other GoogleTest cases risks leaving patched code or trampoline state behind if a later test in the same binary crashes or aborts mid-run. Document the choice and the reasoning; both are legitimate per this story's README.

## Functions and Classes

N/A - this task is a design decision, not code. It directly informs task 02's `TargetFunction`/`HookFunction` (or equivalent) and the CMake wiring task 02 and 03 build on.

## Constraints

- The chosen target function must have no side effect visible outside the test process — no network, filesystem, or registry access, and no observable change beyond what the test itself controls (e.g. a local call counter).
- The chosen target function must be guaranteed to have real, patchable machine code at a stable address — a local function needs `__declspec(noinline)` (or an equivalent compiler barrier); a well-known API like `Sleep` already satisfies this by construction.
- The isolation decision must consider that this is the *first* real (non-mocked) hook installation in the entire roadmap — unlike every unit/mock test in stories 01.0-04.0, a bug here patches live, executing code in the test process.

## Success criteria

- [ ] A target function is named and justified against the side-effect-free and stable-address constraints above.
- [ ] The `mhook_tests`-vs-standalone-executable decision is made and documented with its reasoning, ready for task 02 to build on.
