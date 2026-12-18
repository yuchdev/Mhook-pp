# 03 - Update includes to disasm public header

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite `mhook.cpp`'s internal includes to use the new library-qualified header forms, and add `mhook/CMakeLists.txt` defining the standalone `mhook` target that depends on `disasm`. After this task, `mhook` is buildable on its own against the restructured `disasm` target from story 01.0, which is the precondition for `mhook-test-app` (story 03.0) to link against it.

## Files

- **Modify** `mhook/src/mhook.cpp`: rewrite its disasm include from the bare angle-bracket form (previously resolved via `mhook/CMakeLists.txt`'s `include_directories(disasm-lib)`) to the public, library-qualified form; rewrite its same-directory quoted include of `mhook.h` to the library-qualified form to match the new public-header convention.
  ```diff
   #include <Windows.h>
   #include <tlhelp32.h>
   #include <stdio.h>

  -#include <disasm.h>
  -#include "mhook.h"
  +#include <disasm/disasm.h>
  +#include <mhook/mhook.h>
  ```
- **Modify** `mhook/include/mhook/mhook.h`: no internal includes exist in this file today (only `<Windows.h>`) — confirmed no-op for this task.
- **Create** `mhook/CMakeLists.txt`:
  ```cmake
  set(TARGET mhook)

  file(GLOB SOURCES src/*.cpp include/mhook/*.h)
  include_directories(include)

  add_library(${TARGET} ${SOURCES})

  target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(${TARGET} PUBLIC disasm)
  ```
  `target_link_libraries(mhook PUBLIC disasm)` both links the `disasm` static library and, because `disasm/CMakeLists.txt` (story 01.0, task 03) marked its include directory `PUBLIC`, transitively makes `<disasm/disasm.h>` resolvable from `mhook.cpp` without `mhook/CMakeLists.txt` repeating the include path.

## Functions and Classes

N/A - no function or type signature changes; this task only rewrites two `#include` lines in `mhook.cpp` and adds a CMake target definition.

## Constraints

- Only `mhook.cpp`'s `#include <disasm.h>` and `#include "mhook.h"` lines change; its `<Windows.h>`, `<tlhelp32.h>`, and `<stdio.h>` system includes are untouched.
- `mhook/CMakeLists.txt` must define a target literally named `mhook` and must link `disasm` via `target_link_libraries` — reason: story 03.0's `mhook-test-app` target and the root `CMakeLists.txt` both assume this exact dependency edge.
- `file(GLOB SOURCES ...)` is kept, matching the existing repo convention and `CLAUDE.md`'s note that CMake must be re-run after adding/removing files — changing to an explicit file list is out of scope.
- No `-D` defines, warning flags, or language-standard flags are added in this task — those belong to milestone 0002.
- `ws2_32` linkage stays with the test-app target (story 03.0), not with `mhook` itself — `mhook` has no direct Winsock dependency; only the test application does.

## Tests

Grep `mhook/src/mhook.cpp` for `#include <disasm.h>` or `#include "mhook.h"` to confirm neither old form remains, and confirm `#include <disasm/disasm.h>` and `#include <mhook/mhook.h>` are present. Once story 03.0's root `CMakeLists.txt` wiring lands, run `cmake --build build --target mhook` and confirm it succeeds; until then, verify in isolation via a scratch root `CMakeLists.txt` that adds both `disasm` and `mhook` subdirectories.

## Success criteria

- [ ] `grep -n '#include <disasm.h>\|#include "mhook.h"' mhook/src/mhook.cpp` returns no match.
- [ ] `grep -n '#include <disasm/disasm.h>\|#include <mhook/mhook.h>' mhook/src/mhook.cpp` shows both rewritten lines.
- [ ] `mhook/CMakeLists.txt` exists, defines target `mhook`, and links `disasm`.
- [ ] A standalone build of `mhook` (via scratch root CMake, or once story 03.0 lands) succeeds with zero new compiler errors.
