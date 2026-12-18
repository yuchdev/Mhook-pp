# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 by proving GoogleTest/GoogleMock is fetchable, configurable, and link-ready from the root build, with the default (no-tests) configuration completely unaffected.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02.

## Functions and Classes

N/A - verification task only.

## Tests

1. **Opt-in fetch:** `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON` succeeds, fetching GoogleTest at the pinned tag with no network or CMake configuration error.
2. **Default unaffected:** `cmake -S . -B build-default` (no `MHOOK_BUILD_TESTS` override, so it defaults `OFF`) succeeds with zero GoogleTest fetch activity and configures `disasm`, `mhook`, `mhook-test-app` exactly as milestone 0002 left them.
3. **Target availability probe:** Add a throwaway scratch executable target in a scratch `CMakeLists.txt` (not committed) that does `target_link_libraries(scratch GTest::gtest_main GTest::gmock)` and confirm it links successfully against the fetched GoogleTest — this proves the target names documented in task 02 are correct, ahead of story 02.0 actually using them.
4. **Testing enabled:** Confirm `build/CTestTestfile.cmake` exists after the `MHOOK_BUILD_TESTS=ON` configure (even if it lists zero tests yet).

## Success criteria

- [ ] `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON` succeeds and fetches GoogleTest at the exact pinned release tag.
- [ ] `cmake -S . -B build-default` succeeds with the option left at its default `OFF` and triggers no GoogleTest fetch.
- [ ] A scratch target linking `GTest::gtest_main` and `GTest::gmock` builds and links successfully.
- [ ] `build/CTestTestfile.cmake` is generated once `enable_testing()` is in effect.
