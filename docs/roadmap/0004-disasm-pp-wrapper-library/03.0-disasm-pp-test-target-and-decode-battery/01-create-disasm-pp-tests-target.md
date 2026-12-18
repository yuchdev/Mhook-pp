# 01 - Create disasm-pp tests target

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add `disasm-pp/tests/CMakeLists.txt` defining the `disasm_pp_tests` GoogleTest executable, linked against `disasm-pp` (which transitively pulls in `disasm`), `GTest::gtest_main`, and `GTest::gmock`, registered with `ctest` via `gtest_discover_tests`, and wired into `disasm-pp/CMakeLists.txt` behind the `MHOOK_BUILD_TESTS` guard — mirroring `disasm/tests/CMakeLists.txt`'s and `mhook/tests/CMakeLists.txt`'s existing structure from milestone 0003. This task stands up the target with a single trivial smoke test; task 02 adds the real decode battery.

## Files

- **Create** `disasm-pp/tests/smoke_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>

  TEST(Smoke, TrueIsTrue) {
    EXPECT_TRUE(true);
  }
  ```
- **Create** `disasm-pp/tests/CMakeLists.txt`:
  ```cmake
  set(TARGET disasm_pp_tests)

  add_executable(${TARGET} smoke_test.cpp decode_battery_test.cpp)
  target_link_libraries(${TARGET} PRIVATE disasm-pp GTest::gtest_main GTest::gmock)

  include(GoogleTest)
  gtest_discover_tests(${TARGET})
  ```
  `decode_battery_test.cpp` is listed here in anticipation of task 02; if task 02 has not yet landed when this task is implemented, start with `smoke_test.cpp` alone and add `decode_battery_test.cpp` to the source list when task 02 creates it.
- **Modify** `disasm-pp/CMakeLists.txt`:
  ```diff
   target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
   target_link_libraries(${TARGET} PUBLIC disasm)
   target_compile_features(${TARGET} PUBLIC cxx_std_20)
  +
  +if (MHOOK_BUILD_TESTS)
  +  add_subdirectory(tests)
  +endif ()
  ```

## Functions and Classes

- `TEST(Smoke, TrueIsTrue)` — GoogleTest macro-generated test case; asserts `true` is true. Its only purpose is proving the `disasm_pp_tests` binary builds, links against `disasm-pp` (and transitively `disasm`), and runs under `ctest`, before the real decode battery is authored in task 02.

## Constraints

- The binary target is named exactly `disasm_pp_tests` (underscore), matching the project's established `_tests` convention (`mhook_tests`), even though the library it tests is the hyphenated `disasm-pp` — this is the one deliberate naming asymmetry called out in the milestone's rationale.
- `disasm_pp_tests` does not need to separately link `disasm` or include its headers — it only needs `disasm-pp`, since `disasm-pp/CMakeLists.txt` already marks its `disasm` link and include directory `PUBLIC`.
- `target_link_libraries(... PRIVATE ...)` is used (not `PUBLIC`), matching `mhook_tests`' existing convention — nothing links against `disasm_pp_tests` itself.
- The `add_subdirectory(tests)` call in `disasm-pp/CMakeLists.txt` must be guarded by `MHOOK_BUILD_TESTS`, identically to `disasm/CMakeLists.txt`'s and `mhook/CMakeLists.txt`'s equivalents.

## Tests

Run `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON && cmake --build build --target disasm_pp_tests` and confirm it builds and links against `disasm-pp` successfully. Run `ctest --test-dir build -R Smoke` and confirm `disasm_pp_tests`' `Smoke.TrueIsTrue` case is discovered and passes alongside the existing `mhook_tests` smoke test.

## Success criteria

- [ ] `cmake --build build --target disasm_pp_tests` succeeds with `MHOOK_BUILD_TESTS=ON`.
- [ ] `ctest --test-dir build -R Smoke` reports `disasm_pp_tests`' `Smoke.TrueIsTrue` case discovered and passing.
- [ ] A default build (`MHOOK_BUILD_TESTS` left at `OFF`) does not configure `disasm-pp/tests/` at all.
