# 01 - Create the C target app

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Stand up `examples/targets/c/` as a new, independently buildable C
executable that calls `MessageBoxA` three times in sequence (before any
hook, while hooked, after unhook), with no hooking logic yet — task 02
adds the actual `mhook` calls. This task only proves the target app itself
builds, links against `user32.lib`, and shows three dialog boxes in
sequence when run manually.

## Files

- **Create** `examples/targets/c/main.c`:
  ```c
  #include <windows.h>
  #include <stdio.h>

  int main(void) {
      printf("Showing dialog #1 (pre-hook)...\n");
      MessageBoxA(NULL, "Original text", "mhook C target", MB_OK);

      printf("(task 02 will install a hook here)\n");
      MessageBoxA(NULL, "Original text", "mhook C target", MB_OK);

      printf("(task 02 will remove the hook here)\n");
      MessageBoxA(NULL, "Original text", "mhook C target", MB_OK);
      return 0;
  }
  ```
- **Create** `examples/targets/c/CMakeLists.txt`:
  ```cmake
  set(TARGET mhook-example-target-c)

  add_executable(${TARGET} main.c)
  target_link_libraries(${TARGET} PRIVATE user32)
  ```
- **Modify** root `CMakeLists.txt`: add
  `add_subdirectory(examples/targets/c)` guarded by an `MHOOK_BUILD_EXAMPLES`
  CMake option (default `ON`), consistent with how milestone 0009's
  `examples/` targets are gated — if milestone 0009 landed a differently
  named option, use that name instead; this task's job is to reuse
  whatever gating convention already exists, not invent a second one.

## Functions and Classes

N/A - this task only wires a build target and a 3-call `main.c`; no
functions beyond `main` are introduced.

## Constraints

- No `mhook` calls yet — this task verifies the target app builds, links,
  and runs standalone, as a baseline before task 02 adds hooking.
- The target name `mhook-example-target-c` is hyphenated, matching this
  project's convention for executable target names (`mhook-test-app`).

## Success criteria

- [ ] `cmake --build build --target mhook-example-target-c` succeeds.
- [ ] Running the built executable manually shows three identical
      `MessageBoxA` dialogs in sequence, each reading "Original text".
- [ ] `examples/targets/c/main.c` contains zero `#include <mhook/...>`
      lines (confirms no hooking logic has been added yet).
