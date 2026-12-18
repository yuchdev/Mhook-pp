# 01 - Raise C++ standard in CMake

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add `target_compile_features(<target> PUBLIC cxx_std_20)` to the two C++ targets' `CMakeLists.txt` files (`mhook` and `mhook-test-app`), making C++20 the required and advertised language standard for every C++ translation unit in the build. `disasm` is permanently excluded: it is a pure-C vendored library (per `CLAUDE.md`) and will never need the C++20 feature requirement, since its sources stay `.c` forever — the project's architecture keeps all C++20 disassembly idioms in a separate, new `disasm-pp` target (added in milestone 0004), which declares `cxx_std_20` directly in its own `CMakeLists.txt` when it is created.

## Files

- **Modify** `mhook/CMakeLists.txt`:
  ```diff
   add_library(${TARGET} ${SOURCES})

   target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
   target_link_libraries(${TARGET} PUBLIC disasm)
  +target_compile_features(${TARGET} PUBLIC cxx_std_20)
  ```
- **Modify** `mhook-test-app/CMakeLists.txt`:
  ```diff
   add_executable(${TARGET} ${SOURCES})

   target_link_libraries(${TARGET} mhook ws2_32)
   add_dependencies(${TARGET} mhook)
  +target_compile_features(${TARGET} PUBLIC cxx_std_20)
  ```

## Functions and Classes

N/A - this task only adds CMake `target_compile_features` calls; no source-level function, type, or signature changes.

## Constraints

- `PUBLIC` visibility is used on both `target_compile_features` calls so the standard requirement propagates to any consumer linking against these targets (relevant once milestone 0003's test targets link against `mhook`) — reason: a `PRIVATE` standard requirement would not propagate and could let a dependent target silently compile at a lower standard.
- Do not set `CMAKE_CXX_STANDARD` / `CMAKE_CXX_STANDARD_REQUIRED` at the root `CMakeLists.txt` — the story's Key constraints call for per-target `target_compile_features` specifically so `disasm`'s C files are unaffected.
- `disasm/CMakeLists.txt` is not touched by this task at all — no `target_compile_features` line is added to it, now or ever; this is a permanent exclusion, not a deferral.
- No source file is modified in this task — if raising the standard alone surfaces a compile error (unlikely, since no new syntax is used yet), that is a signal the task should be split further, not silently patched here.

## Tests

Run `cmake -S . -B build` and `cmake --build build` for each of the two C++ targets individually (`--target mhook`, `--target mhook-test-app`) and confirm each still builds successfully under the new standard requirement, with no new compile errors (warnings are addressed in task 02). Also run `cmake --build build --target disasm` and confirm it is entirely unaffected by this task.

## Success criteria

- [ ] `grep -n 'cxx_std_20' mhook/CMakeLists.txt mhook-test-app/CMakeLists.txt` shows the new line in both files.
- [ ] `grep -n 'cxx_std_20' disasm/CMakeLists.txt` shows no match — `disasm` never gets `cxx_std_20`.
- [ ] `cmake --build build` succeeds for all three targets (`disasm`, `mhook`, `mhook-test-app`) with zero new compile errors introduced by the standard-version change.
- [ ] No `.c` file under `disasm/src/` is renamed or has its compiled language changed by this task.
