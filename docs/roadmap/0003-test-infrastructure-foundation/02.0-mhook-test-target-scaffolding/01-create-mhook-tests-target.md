# 01 - Create mhook tests target

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add `mhook/tests/CMakeLists.txt` defining an `mhook_tests` executable linked against `mhook` (which transitively pulls in `disasm`), `GTest::gtest_main`, and `GTest::gmock`, containing exactly one trivial `TEST(Smoke, TrueIsTrue)` case, and wire it into `mhook/CMakeLists.txt` behind the `MHOOK_BUILD_TESTS` guard. `disasm` itself gets no equivalent test target in this story — see the story's [README.md](README.md) Scope for why.

## Files

- **Create** `mhook/tests/smoke_test.cpp`:
  ```cpp
  #include <gtest/gtest.h>

  TEST(Smoke, TrueIsTrue) {
    EXPECT_TRUE(true);
  }
  ```
- **Create** `mhook/tests/CMakeLists.txt`:
  ```cmake
  set(TARGET mhook_tests)

  add_executable(${TARGET} smoke_test.cpp)
  target_link_libraries(${TARGET} PRIVATE mhook GTest::gtest_main GTest::gmock)

  include(GoogleTest)
  gtest_discover_tests(${TARGET})
  ```
- **Modify** `mhook/CMakeLists.txt`:
  ```diff
   target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
   target_link_libraries(${TARGET} PUBLIC disasm)
   target_compile_features(${TARGET} PUBLIC cxx_std_20)
   ...
  +
  +if (MHOOK_BUILD_TESTS)
  +  add_subdirectory(tests)
  +endif ()
  ```

## Functions and Classes

- `TEST(Smoke, TrueIsTrue)` — GoogleTest macro-generated test case; asserts `true` is true. Its only purpose is proving the `mhook_tests` binary builds, links against `mhook` (and transitively `disasm`), and runs under `ctest`.

## Constraints

- Exactly one test case in this task — no test exercising `Mhook_SetHook`/`Mhook_Unhook` or any internal `mhook.cpp` function yet; that begins once the Win32 mocking seam (story 03.0) exists and real test authoring starts in milestone 0005.
- `mhook_tests` does not need to separately link `disasm` or `GTest` for `disasm` — it only needs `mhook`, since `mhook/CMakeLists.txt` already marks its `disasm` link and include directory `PUBLIC`.
- `include(GoogleTest)` + `gtest_discover_tests` (not a bare `add_test`) is required per the story's Key constraints, so individual `TEST` cases register with `ctest` individually once more are added later.
- The `add_subdirectory(tests)` call in `mhook/CMakeLists.txt` must be guarded by `MHOOK_BUILD_TESTS`, matching story 01.0's convention — a default build (`MHOOK_BUILD_TESTS=OFF`) must not attempt to configure `mhook/tests/` at all.

## Tests

Run `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON && cmake --build build --target mhook_tests` and confirm it builds and links against `mhook` successfully. Run `ctest --test-dir build -R Smoke` and confirm `mhook_tests`' `Smoke.TrueIsTrue` case is discovered and passes.

## Success criteria

- [ ] `cmake --build build --target mhook_tests` succeeds with `MHOOK_BUILD_TESTS=ON`.
- [ ] `ctest --test-dir build -R Smoke` reports one passing test, from `mhook_tests`.
- [ ] A default build (`MHOOK_BUILD_TESTS` left at `OFF`) does not configure `mhook/tests/` at all.
