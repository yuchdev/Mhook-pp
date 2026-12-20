# 01 - Create the C++ target app

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Stand up `examples/targets/cpp/` as a new C++20 executable showing the
same three-dialog sequence as story 01.0's C target app, with no hooking
logic yet — task 02 adds the `mhook::Hook`-based hook. Mirrors story
01.0's task 01 exactly, but compiled as C++.

## Files

- **Create** `examples/targets/cpp/main.cpp`:
  ```cpp
  #include <windows.h>
  #include <iostream>

  int main() {
      std::cout << "Showing dialog #1 (pre-hook)...\n";
      MessageBoxA(nullptr, "Original text", "mhook C++ target", MB_OK);

      std::cout << "(task 02 will install a hook here)\n";
      MessageBoxA(nullptr, "Original text", "mhook C++ target", MB_OK);

      std::cout << "(task 02's hook will have gone out of scope here)\n";
      MessageBoxA(nullptr, "Original text", "mhook C++ target", MB_OK);
      return 0;
  }
  ```
- **Create** `examples/targets/cpp/CMakeLists.txt`:
  ```cmake
  set(TARGET mhook-example-target-cpp)

  add_executable(${TARGET} main.cpp)
  target_compile_features(${TARGET} PRIVATE cxx_std_20)
  target_link_libraries(${TARGET} PRIVATE user32)
  ```
- **Modify** root `CMakeLists.txt`: add
  `add_subdirectory(examples/targets/cpp)` under the same
  `MHOOK_BUILD_EXAMPLES` gate as story 01.0's target.

## Functions and Classes

N/A - build scaffolding only; `main` is the only function, with no
hooking logic yet.

## Constraints

- No `#include <mhook/...>` of any kind yet — confirms this task's diff
  is pure scaffolding, matching story 01.0's task 01 pattern.

## Success criteria

- [ ] `cmake --build build --target mhook-example-target-cpp` succeeds
      under `/std:c++20 /W4 /WX`.
- [ ] Running the built executable manually shows three identical dialogs
      reading "Original text".
