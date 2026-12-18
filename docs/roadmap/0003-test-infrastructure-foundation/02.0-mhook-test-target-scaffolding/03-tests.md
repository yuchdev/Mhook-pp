# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 by proving, from a clean build, that `mhook_tests` builds, that `ctest` discovers and passes its smoke test, and that the default (`MHOOK_BUILD_TESTS=OFF`) configuration remains completely unaffected. `disasm` has no test target to verify here — see the story's [README.md](README.md) Scope.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02.

## Functions and Classes

N/A - verification task only.

## Tests

1. **Clean build with tests on:** Delete `build/`, run `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON && cmake --build build`. Confirm `mhook_tests` builds successfully alongside `disasm`, `mhook`, `mhook-test-app`.
2. **ctest pass:** `ctest --test-dir build --output-on-failure` reports `100% tests passed, 0 tests failed out of 1`.
3. **Default unaffected:** Delete `build-default/` if present, run `cmake -S . -B build-default` (no override, defaults `OFF`), and confirm `mhook_tests` is not configured, and no GoogleTest fetch occurs.
4. **Quality-gate re-check:** Run `scripts/check_format.sh` (from milestone 0002) against the new `mhook/tests/smoke_test.cpp` file and confirm it is already formatted per `.clang-format`'s rules (or format it if not, before considering this task done).

## Success criteria

- [ ] A clean `cmake --build build` with `MHOOK_BUILD_TESTS=ON` builds `mhook_tests` with zero errors.
- [ ] `ctest --test-dir build --output-on-failure` reports exactly 1 test, passing.
- [ ] A default-options configure builds no test target and triggers no GoogleTest fetch.
- [ ] `mhook/tests/smoke_test.cpp` passes `scripts/check_format.sh`.
