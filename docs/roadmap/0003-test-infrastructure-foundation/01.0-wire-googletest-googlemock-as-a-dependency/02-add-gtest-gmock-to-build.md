# 02 - Add GTest/GMock to the build

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm `GTest::gtest_main` and `GTest::gmock` are the exact target names that become link-able once `FetchContent_MakeAvailable(googletest)` runs (task 01), and add the `enable_testing()` call at root scope so story 02.0's `tests/` subdirectories can register with `ctest`. This task is the bridge between "GoogleTest source is fetched" (task 01) and "a `tests/` subdirectory can actually consume it" (story 02.0).

## Files

- **Modify** `/CMakeLists.txt` (root):
  ```diff
     set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
     FetchContent_MakeAvailable(googletest)
  +  enable_testing()
   endif ()

   add_subdirectory(disasm)
   add_subdirectory(mhook)
   add_subdirectory(mhook-test-app)
  ```
- **Modify** `docs/dev/testing.md` (from task 01): add a short note confirming the exact target names (`GTest::gtest_main`, `GTest::gmock`) that a `tests/CMakeLists.txt` should link against, since `FetchContent_MakeAvailable` for GoogleTest 1.15.x aliases these as the standard consumption targets (GoogleTest's own `CMakeLists.txt` defines `gtest`, `gtest_main`, `gmock`, `gmock_main`, and the `GTest::` aliases).

## Functions and Classes

N/A - this task only adds an `enable_testing()` call and a documentation note; no C++ function, class, or type is introduced.

## Constraints

- `enable_testing()` must be called before any `add_subdirectory` that will itself call `add_test`/`gtest_discover_tests` (story 02.0's `disasm/tests` and `mhook/tests`) — reason: CMake requires `enable_testing()` to be in scope at or above the directory where tests are registered for `ctest` to see them.
- `enable_testing()` is placed inside the `if (MHOOK_BUILD_TESTS)` guard, not unconditionally at root scope — reason: if tests are not being built, there is nothing to register, and keeping the guard consistent avoids a stray no-op `ctest` target when `MHOOK_BUILD_TESTS=OFF`.
- Do not yet add `disasm/tests/CMakeLists.txt` or `mhook/tests/CMakeLists.txt` in this task — those are story 02.0's tasks; this task's scope is strictly "make the root build ready to host them."

## Tests

Run `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON` and confirm `enable_testing()` is in effect (e.g. by checking that `build/CTestTestfile.cmake` is generated at the root build directory, even though it will list zero tests until story 02.0 adds test targets).

## Success criteria

- [ ] `grep -n 'enable_testing' CMakeLists.txt` shows the call inside the `MHOOK_BUILD_TESTS` guard, after `FetchContent_MakeAvailable`.
- [ ] `cmake -S . -B build -DMHOOK_BUILD_TESTS=ON` generates a root-level `CTestTestfile.cmake` in the build directory.
- [ ] `docs/dev/testing.md` names the exact link targets (`GTest::gtest_main`, `GTest::gmock`) a future `tests/CMakeLists.txt` should use.
