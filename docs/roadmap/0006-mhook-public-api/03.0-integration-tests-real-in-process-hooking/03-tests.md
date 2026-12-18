# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and milestone 0006 — by confirming both integration tests (task 01's C ABI test, task 02's C++20 wrapper test) are wired into the build, pass reliably, and are correctly separated from the fast unit-test suite; this task is the final gate for the whole milestone.

## Files

- **Modify** `mhook/tests/CMakeLists.txt`: confirm the `mhook_integration_tests` target (or equivalent filter/tag) includes both `mhook_c_api_integration_test.cpp` and `mhook_cxx_wrapper_integration_test.cpp`, and that running the fast unit-test suite (`mhook_tests` from milestones 0004/0005's stories) does not transitively run these integration tests by default (e.g. `ctest -L unit` vs `-L integration`, or two separate CTest-registered executables — confirmed against whichever mechanism the as-built milestone 0003 test infrastructure actually supports).
- No new test code is added in this task beyond what tasks 01 and 02 already wrote — this is a closeout/verification pass.

## Functions and Classes

N/A - this task verifies build/test wiring only.

## Tests

- `MhookCApiIntegrationTest.InstallsCallsAndRemovesRealHook` (from task 01) — re-confirmed passing.
- `MhookCxxWrapperIntegrationTest.RaiiHookInstallsAndAutoUnhooksOnRealFunction` (from task 02) — re-confirmed passing.
- A build-wiring check: the two integration tests run under a distinct CTest label/target from the unit-test suite, and both pass when that label/target is invoked.

## Success criteria

- [ ] Both integration tests pass when run together, back to back, in the same test binary/process (proving no cross-test interference — e.g. task 01's hook/unhook cycle does not leave global state that breaks task 02's).
- [ ] The integration tests are demonstrably separated from the unit-test suite (e.g. `ctest -L unit` excludes them, `ctest -L integration` runs only them, or the equivalent for whatever mechanism was chosen).
- [ ] `mhook` and its test targets build clean under `/W4 /WX`.
- [ ] Milestone 0006's exit condition is met: `mhook_tests` (including its integration suite) installs and removes a real in-process hook through both the C ABI and the C++20 wrapper, and both known header defects (the `_M_IX86_X64` no-op macro and the "succef, favle" typo) are fixed and regression-tested.
- [ ] Story 03.0's row — and the milestone's overall status — in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
