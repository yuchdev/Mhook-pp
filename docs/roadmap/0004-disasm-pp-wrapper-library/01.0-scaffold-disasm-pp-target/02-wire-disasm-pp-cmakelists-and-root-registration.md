# 02 - Wire disasm-pp CMakeLists and root registration

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Write `disasm-pp/CMakeLists.txt`, defining the `disasm-pp` static library target, linking it `PUBLIC` against `disasm`, declaring `cxx_std_20` directly on `disasm-pp` itself, and exposing `disasm-pp/include` as a public include directory. Register the new target in the root `CMakeLists.txt`. After this task, `cmake --build build --target disasm-pp` succeeds from a clean configure, with `disasm-pp` producing an (initially empty-bodied) library that links `disasm`.

## Files

- **Create** `disasm-pp/CMakeLists.txt`:
  ```cmake
  set(TARGET disasm-pp)

  file(GLOB SOURCES src/*.cpp include/disasm-pp/*.hpp)

  add_library(${TARGET} ${SOURCES})

  target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(${TARGET} PUBLIC disasm)
  target_compile_features(${TARGET} PUBLIC cxx_std_20)
  ```
  `file(GLOB ...)` matches `disasm/CMakeLists.txt`'s and `mhook/CMakeLists.txt`'s existing pattern (re-run CMake after adding or removing files, per `CLAUDE.md`). Until story 02.0 adds `src/disasm.cpp` and `include/disasm-pp/disasm.hpp`, this glob may match zero files; a CMake-level static library target with no sources is legal but produces an empty archive — if the toolchain in use rejects a zero-source `add_library`, this task adds one trivial placeholder `.cpp` (e.g. a single comment) only as a stopgap, removed the moment story 02.0 lands real content.
- **Modify** `/CMakeLists.txt` (root):
  ```diff
   cmake_minimum_required(VERSION 3.0)
   project(mhook)

   option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)
   option(MHOOK_BUILD_TESTS "Build GoogleTest-based unit/mock test targets" OFF)
   ...

   add_subdirectory(disasm)
  +add_subdirectory(disasm-pp)
   add_subdirectory(mhook)
   add_subdirectory(mhook-test-app)
  ```

## Functions and Classes

N/A - this task only adds CMake target/build-graph wiring; no C++ function, class, or type is introduced.

## Constraints

- `target_link_libraries(disasm-pp PUBLIC disasm)` — `PUBLIC` (not `PRIVATE`), so that a consumer of `disasm-pp` (milestone 0005's `mhook`) transitively receives `disasm`'s include directories and link dependency without needing to name `disasm` itself.
- `target_compile_features(disasm-pp PUBLIC cxx_std_20)` is declared only on `disasm-pp` — this task must not add `cxx_std_20` to `disasm/CMakeLists.txt`; per milestone 0002's corrected scope, `disasm` is a permanently pure-C target with no C++ standard requirement of its own.
- `add_subdirectory(disasm-pp)` is placed after `add_subdirectory(disasm)` and before `add_subdirectory(mhook)` in the root `CMakeLists.txt`, per the story's Key constraints.
- No existing line in the root `CMakeLists.txt` is reordered or removed beyond inserting the one new `add_subdirectory(disasm-pp)` line — this task is additive only.

## Tests

Run `cmake -S . -B build` from repo root and confirm zero configuration errors. Run `cmake --build build --target disasm-pp` and confirm it builds (as an empty or near-empty static library) with no link errors against `disasm`. Run `cmake --build build` (full build, all targets) and confirm `disasm`, `disasm-pp`, `mhook`, and `mhook-test-app` all still build successfully — `mhook` and `mhook-test-app` do not yet depend on `disasm-pp` (that is milestone 0005), so their build must be entirely unaffected by this task.

## Success criteria

- [ ] `grep -n 'add_subdirectory(disasm-pp)' CMakeLists.txt` shows the new line, positioned after `add_subdirectory(disasm)` and before `add_subdirectory(mhook)`.
- [ ] `grep -n 'cxx_std_20' disasm-pp/CMakeLists.txt` shows the new target declaring it; `grep -n 'cxx_std_20' disasm/CMakeLists.txt` shows no match.
- [ ] `cmake --build build --target disasm-pp` succeeds from a clean `build/` directory.
- [ ] `cmake --build build` (all targets) succeeds with `mhook` and `mhook-test-app` behavior completely unchanged from before this task.
