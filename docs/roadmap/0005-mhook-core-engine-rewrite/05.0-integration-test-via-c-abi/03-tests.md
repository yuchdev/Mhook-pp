# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 05.0 by confirming the C ABI integration test from task 02 is wired into the build, passes reliably, and runs cleanly alongside the unit/mock test suites from stories 01.0-04.0 and milestone 0003/0004 — this is the final gate before story 06.0 stands up the CI workflow that will run all of them together.

## Files

- **Modify** `mhook/tests/CMakeLists.txt`: confirm `mhook_c_abi_integration_test.cpp` (or its standalone executable, per task 01's decision) is registered with CTest, and that building with `-DMHOOK_BUILD_TESTS=ON` produces it alongside `mhook_tests`, `disasm_pp_tests`, and `win32_api_teardown_test`.
- No new test code is added in this task beyond what task 02 already wrote — this is a closeout/verification pass.

## Functions and Classes

N/A - this task verifies build/test wiring only.

## Tests

- `MhookCAbiIntegrationTest.InstallsCallsAndRemovesRealHook` (from task 02) — re-confirmed passing.
- A build-wiring check: `ctest --test-dir build -N` lists the new integration test (under whichever name task 01's isolation choice produced) alongside the existing `mhook_tests`/`disasm_pp_tests`/`Win32Api.StaticTeardown` entries.
- A back-to-back run: the new integration test passes when run in the same `ctest` invocation as the rest of the suite, with no cross-test interference (confirming the isolation choice from task 01 was sound).

## Success criteria

- [ ] `cmake -S . -B build -A x64 -DMHOOK_BUILD_TESTS=ON && cmake --build build --config Debug && ctest --test-dir build -C Debug --output-on-failure` runs the new integration test to completion, passing, alongside every other registered test.
- [ ] `mhook` and its test targets build clean under `/W4 /WX`.
- [ ] This is the first point in the roadmap where a real, unmocked Win32 hook has been installed and removed and confirmed working — stories 01.0-04.0's rewritten internals are now validated end-to-end, not just unit/mock-tested in isolation.
- [ ] Story 05.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
