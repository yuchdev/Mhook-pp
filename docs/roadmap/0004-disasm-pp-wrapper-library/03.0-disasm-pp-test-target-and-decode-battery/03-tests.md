# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and with it, milestone 0004 — by proving, from a clean build, that `disasm_pp_tests` builds, that `ctest` discovers and passes every case in the decode battery alongside the existing smoke test, and that the milestone's zero-touch guarantee on `disasm/` still holds after the full wrapper-plus-tests implementation.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02 and, by extension, the whole milestone.

## Functions and Classes

N/A - build/verification task only.

## Tests

1. **Clean rebuild:** Delete `build/` entirely, run `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON`, then `cmake --build build`, and confirm `disasm`, `disasm-pp`, `disasm_pp_tests`, `mhook`, `mhook_tests`, and `mhook-test-app` all build with zero errors.
2. **ctest gate:** Run `ctest --test-dir build -R disasm_pp_tests` and confirm it passes — this is the milestone's closeout gate. Confirm the output lists both `Smoke.TrueIsTrue` and all four `DecodeBattery.*` cases from story 03.0.
3. **Default unaffected:** Run `cmake -S . -B build-default` (no `MHOOK_BUILD_TESTS` override, defaults `OFF`) and confirm `disasm-pp/tests/` is not configured and no test target is built.
4. **Milestone-wide zero-touch confirmation:** Run `git diff -- disasm/` (or `git status --porcelain -- disasm/` if never committed) one final time and confirm it is empty — the same check story 01.0's task 03 ran, re-confirmed now that the full wrapper and its test battery exist, proving the milestone never needed to touch `disasm/` at any point.

## Success criteria

- [ ] A clean `cmake --build build` with `MHOOK_BUILD_TESTS=ON` builds `disasm-pp` and `disasm_pp_tests` with zero errors.
- [ ] `ctest -R disasm_pp_tests` passes, reporting 5 tests total (1 smoke + 4 decode-battery cases).
- [ ] A default build (`MHOOK_BUILD_TESTS=OFF`) does not configure `disasm-pp/tests/`.
- [ ] `git diff -- disasm/` is empty — confirming the milestone's exit condition that `disasm` was never modified beyond milestone 0001's relocation.
