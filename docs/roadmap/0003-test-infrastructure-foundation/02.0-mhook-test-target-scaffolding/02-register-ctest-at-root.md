# 02 - Register ctest at root

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm `ctest`, invoked from the root build directory, discovers and runs `mhook_tests`' smoke test now that `enable_testing()` (story 01.0, task 02) is called at root scope before `add_subdirectory(mhook)` — and that `mhook`'s own conditional `add_subdirectory(tests)` (task 01) is nested correctly underneath. Update `docs/dev/testing.md` with the confirmed `ctest` invocation and expected output.

## Files

- **Modify** `docs/dev/testing.md` (from story 01.0): add a "Running the full test suite" section.
  ```markdown
  ## Running the full test suite

  \`\`\`
  cmake -S . -B build -DMHOOK_BUILD_TESTS=ON
  cmake --build build
  ctest --test-dir build --output-on-failure
  \`\`\`

  Expect one passing test today: `Smoke.TrueIsTrue` from `mhook_tests`. It is
  a placeholder proving the harness runs end to end; real test cases are
  added alongside the mhook core engine rewrite (milestone 0005 onward).
  `disasm` itself has no test target here — it is tested only transitively,
  through `disasm_pp_tests` once the `disasm-pp` wrapper target exists
  (milestone 0004).
  ```
- **Modify** `/CMakeLists.txt` (root) only if verification in this task finds `enable_testing()`'s scope does not already reach the nested `mhook/tests` subdirectory (expected to already work correctly, since CMake's `enable_testing()` applies to the directory it's called in and all subdirectories added afterward, including subdirectories-of-subdirectories) — if no fix is needed, this file is left unmodified by this task and that is recorded as the task's actual outcome.

## Functions and Classes

N/A - this task is a verification-and-documentation pass; no new function, class, or CMake target is introduced beyond what task 01 already defined.

## Constraints

- Do not duplicate or move the `enable_testing()` call — it is already correctly placed by story 01.0, task 02; this task only verifies that placement is sufficient for the nested `tests/` subdirectory introduced by task 01, rather than re-adding it elsewhere.
- Any fix applied here (only if verification reveals one is needed) must be the minimal CMake change that makes `ctest --test-dir build` discover `mhook_tests`' tests — not a broader restructuring of the test registration approach.

## Tests

From a clean `build/` directory: `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON && cmake --build build && ctest --test-dir build --output-on-failure`. Confirm the output lists `mhook_tests`' `Smoke.TrueIsTrue` case and reports `100% tests passed, 0 tests failed out of 1`.

## Success criteria

- [ ] `ctest --test-dir build --output-on-failure` run from a clean build reports exactly 1 passing test, attributable to `mhook_tests`.
- [ ] `docs/dev/testing.md` documents the exact `ctest` invocation and its expected output.
- [ ] No duplicate `enable_testing()` call was introduced to achieve this.
