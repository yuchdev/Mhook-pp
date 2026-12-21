# 02 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and milestone 0006 — by confirming task 01's C++20 wrapper integration test is wired into the build, passes reliably, and is correctly separated from the fast unit-test suite; this task is the final gate for the whole milestone.

## Files

- **Modify** `mhook/tests/CMakeLists.txt`: confirm the integration test target/filter (or equivalent tag) includes `mhook_cxx_wrapper_integration_test.cpp`, and that running the fast unit-test suite (`mhook_tests` from milestones 0004/0005's stories) does not transitively run it by default (e.g. `ctest -L unit` vs `-L integration`, or two separate CTest-registered executables — confirmed against whichever mechanism the as-built milestone 0003 test infrastructure actually supports, and consistent with how milestone 0005 story 05.0's C ABI integration test is already organized).
- No new test code is added in this task beyond what task 01 already wrote — this is a closeout/verification pass.

## Functions and Classes

N/A - this task verifies build/test wiring only.

## Tests

- `MhookCxxWrapperIntegrationTest.RaiiHookInstallsAndAutoUnhooksOnRealFunction` (from task 01) — re-confirmed passing.
- A build-wiring check: the integration test runs under a distinct CTest label/target from the unit-test suite, alongside milestone 0005 story 05.0's C ABI integration test, with both passing when that label/target is invoked.

## Success criteria

- [ ] The C++20 wrapper integration test passes when run back to back with milestone 0005 story 05.0's C ABI integration test, in the same test binary/process or CTest invocation (proving no cross-test interference).
- [ ] The integration test is demonstrably separated from the unit-test suite (e.g. `ctest -L unit` excludes it, `ctest -L integration` runs only it, or the equivalent for whatever mechanism was chosen).
- [ ] `mhook` and its test targets build clean under `/W4 /WX`.
- [ ] Milestone 0006's exit condition is met: `mhook_tests` (including its integration suite) installs and removes a real in-process hook through the C++20 wrapper — the C ABI's equivalent has already been proven in milestone 0005 — and both known header defects (the `_M_IX86_X64` no-op macro and the "succef, favle" typo) are fixed and regression-tested.
- [ ] Story 03.0's row — and the milestone's overall status — in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
