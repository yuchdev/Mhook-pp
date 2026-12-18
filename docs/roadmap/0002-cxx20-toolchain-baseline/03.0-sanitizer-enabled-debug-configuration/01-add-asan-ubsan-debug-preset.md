# 01 - Add ASan/UBSan Debug preset

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add a root-level `option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)` and wire it into all three targets' `CMakeLists.txt` so that, when turned on, the Debug configuration compiles and links with `/fsanitize=address`.

## Files

- **Modify** `/CMakeLists.txt` (root):
  ```diff
   cmake_minimum_required(VERSION 3.0)
   project(mhook)

  +option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)
  +
   add_subdirectory(disasm)
   add_subdirectory(mhook)
   add_subdirectory(mhook-test-app)
  ```
- **Modify** `disasm/CMakeLists.txt`, `mhook/CMakeLists.txt`, `mhook-test-app/CMakeLists.txt` (identical block added to each, after the existing `target_compile_features`/warning-flag lines from story 01.0):
  ```cmake
  if (MHOOK_ENABLE_ASAN AND MSVC)
    target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
  endif ()
  ```

## Functions and Classes

N/A - this task only adds a CMake option and conditional compile-option wiring; no source code is changed.

## Constraints

- The option name must be exactly `MHOOK_ENABLE_ASAN` — reason: this is the name the milestone's plan.md and this story's documentation (task 02) both reference, and milestone 0005's mock-test workflow will be told to set this exact option.
- The `$<$<CONFIG:Debug>:...>` generator expression scopes the flag to Debug only, per the story's Key constraints — ASan must not silently leak into a Release build.
- Guard with `AND MSVC` — reason: per `CLAUDE.md`, this is a Windows-only project built with a Visual Studio toolchain (or MinGW cross-compiler); the MSVC-specific `/fsanitize=address` flag would be rejected by a MinGW/clang toolchain, so the option is a no-op (not an error) on non-MSVC generators until/unless a future milestone adds a clang-specific equivalent.
- No source file is modified — this is purely a build-flag addition, consistent with the story's Key constraints that no source change is required.

## Tests

Configure once with the option off (`cmake -S . -B build`) and once with it on (`cmake -S . -B build-asan -DMHOOK_ENABLE_ASAN=ON`), build both in Debug, and confirm: the default build is unaffected (no `/fsanitize=address` in its compiler invocation), and the ASan build's compiler invocation includes the flag and the resulting binary links against the ASan runtime (MSVC adds this automatically when the flag is set).

## Success criteria

- [ ] `grep -n 'MHOOK_ENABLE_ASAN' CMakeLists.txt disasm/CMakeLists.txt mhook/CMakeLists.txt mhook-test-app/CMakeLists.txt` shows the option declaration and all three conditional blocks.
- [ ] A Debug build with `-DMHOOK_ENABLE_ASAN=ON` on MSVC x64 compiles and links successfully with `/fsanitize=address` applied.
- [ ] A default Debug build (option left at its `OFF` default) shows no sanitizer flag in its compiler invocation and behaves identically to the pre-story build.
