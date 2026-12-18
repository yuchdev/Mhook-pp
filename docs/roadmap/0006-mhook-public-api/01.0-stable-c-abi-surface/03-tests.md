# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 with a regression unit test/compile-time check asserting the `_M_IX86_X64` fix behaves correctly per architecture (or, if removed, that no reference remains), plus a doc-lint check confirming the Doxygen typo is gone.

## Files

- **Create** `mhook/tests/mhook_header_tests.cpp`:
  ```cpp
  #include <gtest/gtest.h>
  #include <mhook/mhook.h>

  // Compile-time regression for the _M_IX86_X64 fix. Exact assertion depends
  // on which option (A: distinguishing value, B: macro removed) task 02 chose.
  #if defined(_M_IX86_X64)
  #if defined(_M_IX86)
  static_assert(_M_IX86_X64 != 0, "macro must be defined and meaningful on x86");
  #elif defined(_M_X64)
  static_assert(_M_IX86_X64 != 0, "macro must be defined and meaningful on x64");
  // If Option A's two values are required to differ across architectures,
  // that is proven by this test file being compiled once per architecture
  // in CI (milestone 0008) rather than in a single translation unit, since
  // _M_IX86 and _M_X64 cannot both be defined in one TU.
  #endif
  #endif

  TEST(MhookHeaderTests, SetHookAndUnhookSignaturesUnchanged) {
      // Compile-time proof via decltype/static_assert that the function
      // pointer types match the documented BOOL(PVOID*, PVOID) / BOOL(PVOID*) shapes.
      static_assert(std::is_same_v<decltype(Mhook_SetHook), BOOL(PVOID*, PVOID)>);
      static_assert(std::is_same_v<decltype(Mhook_Unhook), BOOL(PVOID*)>);
      SUCCEED();
  }
  ```
- **Create** `scripts/check_no_header_typos.py` (or extend an existing doc-lint script, confirmed against what milestone 0001-0003 may have already introduced for `docs/`) — a small script asserting `mhook/include/mhook/mhook.h` contains neither the substring "succef" nor "favle", run as a CTest step or CI check.
- **Modify** `mhook/CMakeLists.txt` / `mhook/tests/CMakeLists.txt`: add the new test file to `mhook_tests`; wire the doc-lint script as an additional CTest entry if the project's test infrastructure supports arbitrary script-based tests (confirm against milestone 0003's as-built CMake test wiring).

## Functions and Classes

N/A - this task adds test/lint code only.

## Tests

- `MhookHeaderTests.SetHookAndUnhookSignaturesUnchanged` — compile-time proof the public function signatures are unchanged from their documented `BOOL(PVOID*, PVOID)` / `BOOL(PVOID*)` shapes.
- A `static_assert`-based compile-time check that `_M_IX86_X64` (if kept per task 02's Option A) is defined and non-zero on whichever architecture the current translation unit targets.
- A doc-lint script/CTest step confirming "succef"/"favle" no longer appear in `mhook.h`.

## Success criteria

- [ ] `mhook_tests` includes `MhookHeaderTests.SetHookAndUnhookSignaturesUnchanged` and it passes.
- [ ] The macro regression check compiles and passes on both an x86 and an x64 build configuration.
- [ ] The doc-lint check for "succef"/"favle" passes (string not found).
- [ ] `mhook_tests` builds and runs clean under `/W4 /WX`.
- [ ] Story 01.0's row in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
