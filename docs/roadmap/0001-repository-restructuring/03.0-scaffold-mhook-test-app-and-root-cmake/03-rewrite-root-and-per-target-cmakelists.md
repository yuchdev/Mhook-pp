# 03 - Rewrite root and per-target CMakeLists

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite the root `CMakeLists.txt` to point at the three new root-level target directories, rewrite `mhook-test-app/CMakeLists.txt` with the new target name `mhook-test-app` linking `mhook` and `ws2_32`, and update the test application's include of `mhook.h` to the new public form. After this task, a clean `cmake -S . -B build` from repo root wires all three new targets end to end.

## Files

- **Modify** `/CMakeLists.txt` (root):
  ```diff
   cmake_minimum_required(VERSION 3.0)
   project(mhook)

  -add_subdirectory(mhook)
  -add_subdirectory(test-application)
  +add_subdirectory(disasm)
  +add_subdirectory(mhook)
  +add_subdirectory(mhook-test-app)
  ```
- **Modify** `mhook-test-app/src/mhook-test-application.cpp`: rewrite its mhook include from the bare angle-bracket form to the library-qualified public form.
  ```diff
   #include <WS2tcpip.h>

  -#include <mhook.h>
  +#include <mhook/mhook.h>
   #include <stdio.h>
   #include <Windows.h>
  ```
- **Create** `mhook-test-app/CMakeLists.txt` (replacing `test-application/CMakeLists.txt`):
  ```cmake
  set(TARGET mhook-test-app)

  file(GLOB SOURCES src/*.cpp include/mhook-test-app/*.h)

  add_executable(${TARGET} ${SOURCES})

  target_link_libraries(${TARGET} mhook ws2_32)
  add_dependencies(${TARGET} mhook)
  ```
  The old `include_directories(${CMAKE_SOURCE_DIR}/mhook/mhook-lib)` line is dropped entirely: `target_link_libraries(${TARGET} mhook)` now resolves `<mhook/mhook.h>` transitively via `mhook/CMakeLists.txt`'s `PUBLIC` include directory (story 02.0, task 03), the same transitive mechanism `mhook` itself uses to resolve `<disasm/disasm.h>` from `disasm`.
- **Delete** `test-application/CMakeLists.txt`: the old per-target build file, once `mhook-test-app/CMakeLists.txt` is confirmed working.

## Functions and Classes

N/A - no function or type signature changes; this task rewrites one `#include` line and two CMake build files.

## Constraints

- The root `CMakeLists.txt`'s `cmake_minimum_required(VERSION 3.0)` and `project(mhook)` lines are untouched in this milestone — only the `add_subdirectory(...)` lines change, per the milestone's Key constraints.
- `mhook-test-app/CMakeLists.txt` must define a target literally named `mhook-test-app` (not the old `mhook_example`) — note this is a target rename, not just a directory rename; anything outside this roadmap that referenced the `mhook_example` target name (there is nothing in-repo today, per the current file inventory) would need updating, but none exists.
- `add_dependencies(mhook-test-app mhook)` is kept even though `target_link_libraries` already implies a build-order dependency — reason: preserves the exact belt-and-suspenders pattern the old `test-application/CMakeLists.txt` used, minimizing incidental build-graph change in a restructuring-only milestone.
- `ws2_32` linkage stays on `mhook-test-app` only, matching the current repo fact that only the test application (not `mhook` itself) needs Winsock.
- Order of `add_subdirectory` calls in root `CMakeLists.txt` is `disasm`, then `mhook`, then `mhook-test-app` — reason: matches each target's dependency order and keeps the file's top-to-bottom reading order intuitive, though CMake's `add_subdirectory` order does not itself enforce build order (`target_link_libraries` does that).

## Tests

Run `cmake -S . -B build` from repo root and confirm zero configuration errors (unresolved subdirectories, missing targets). Run `cmake --build build` and confirm all three targets (`disasm`, `mhook`, `mhook-test-app`) build successfully, with `mhook-test-app` linking against both `mhook` and `ws2_32` with no unresolved symbols.

## Success criteria

- [ ] Root `CMakeLists.txt` contains exactly `add_subdirectory(disasm)`, `add_subdirectory(mhook)`, `add_subdirectory(mhook-test-app)` and no reference to `add_subdirectory(test-application)`.
- [ ] `mhook-test-app/CMakeLists.txt` defines target `mhook-test-app`, links `mhook` and `ws2_32`, and declares `add_dependencies(mhook-test-app mhook)`.
- [ ] `grep -n '#include <mhook.h>' mhook-test-app/src/mhook-test-application.cpp` returns no match; `grep -n '#include <mhook/mhook.h>'` shows the rewritten line.
- [ ] `cmake -S . -B build && cmake --build build` succeeds from a clean `build/` directory with all three targets built.
