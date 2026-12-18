# 03 - Rewrite internal includes to disasm style

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Rewrite every internal, same-directory `#include "x.h"` line across the 9 migrated disasm files to the library-qualified `#include <disasm/x.h>` form, and add `disasm/CMakeLists.txt` defining the standalone `disasm` static library target. After this task, `disasm` is buildable on its own with its `-I` root set to `disasm/include/`, which is the precondition for `mhook` (story 02.0) to link against it by header path instead of a relative `../../` reach into `mhook/disasm-lib`.

## Files

- **Modify** `disasm/src/cpu.c`: rewrite its one internal include.
  ```diff
  -#include "cpu.h"
  +#include <disasm/cpu.h>
   #include <assert.h>
  ```
- **Modify** `disasm/src/disasm.c`: rewrite its one internal include; its `<assert.h>`/`<windows.h>` system includes are untouched.
  ```diff
   #include <assert.h>
   #include <windows.h>
  -#include "disasm.h"
  +#include <disasm/disasm.h>
  ```
- **Modify** `disasm/src/disasm_x86.c`: rewrite its three internal includes.
  ```diff
   #include <assert.h>
  -#include "disasm.h"
  -#include "cpu.h"
  +#include <disasm/disasm.h>
  +#include <disasm/cpu.h>
   ...
  -#include "disasm_x86_tables.h"
  +#include <disasm/disasm_x86_tables.h>
  ```
- **Modify** `disasm/src/misc.c`: rewrite its one internal include.
  ```diff
  -#include "misc.h"
  +#include <disasm/misc.h>
   #include <assert.h>
  ```
- **Modify** `disasm/include/disasm/cpu.h`: rewrite its one internal include; `<windows.h>` is untouched.
  ```diff
   #include <windows.h>
  -#include "misc.h"
  +#include <disasm/misc.h>
  ```
- **Modify** `disasm/include/disasm/disasm.h`: rewrite its two internal includes (one near the top, one trailing include of `disasm_x86.h` near the end of the file).
  ```diff
   #include <windows.h>
   #include <stdio.h>
  -#include "misc.h"
  +#include <disasm/misc.h>
   ...
  -#include "disasm_x86.h"
  +#include <disasm/disasm_x86.h>
  ```
- **Modify** `disasm/include/disasm/disasm_x86.h`: no internal includes exist in this file today — confirmed no-op for this task, left listed for completeness since it is one of the 9 migrated files.
- **Modify** `disasm/include/disasm/disasm_x86_tables.h`: no internal includes exist in this file today — confirmed no-op; this file is pure opcode/operand table data per `CLAUDE.md` and gets no content change beyond having already moved in task 02.
- **Modify** `disasm/include/disasm/misc.h`: no internal includes exist in this file today (only system headers `<windows.h>`, `<stdio.h>`, `<stdarg.h>`, `<assert.h>`) — confirmed no-op.
- **Create** `disasm/CMakeLists.txt`:
  ```cmake
  set(TARGET disasm)

  file(GLOB SOURCES src/*.c include/disasm/*.h)
  include_directories(include)

  add_library(${TARGET} ${SOURCES})

  target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  ```
  The `target_include_directories(... PUBLIC ...)` line is what lets `mhook/CMakeLists.txt` (story 02.0) pick up `<disasm/x.h>` resolution transitively via `target_link_libraries(mhook disasm)`, without repeating the include path.

## Functions and Classes

N/A - no function or type signature changes; this task only rewrites preprocessor `#include` directives and adds a CMake target definition. No new function, class, or struct is introduced.

## Constraints

- Only same-directory quoted includes of the 5 disasm headers are rewritten (`"cpu.h"`, `"disasm.h"`, `"disasm_x86.h"`, `"disasm_x86_tables.h"`, `"misc.h"`) — system includes (`<assert.h>`, `<windows.h>`, `<stdio.h>`, `<stdarg.h>`) are left exactly as they are, since they are not part of this migration's scope.
- The new `disasm/CMakeLists.txt` must define a target literally named `disasm` — reason: story 02.0's `mhook/CMakeLists.txt` and story 03.0's root `CMakeLists.txt` both reference this exact target name.
- `file(GLOB SOURCES ...)` is kept (matching the existing repo convention in `mhook/CMakeLists.txt` and `test-application/CMakeLists.txt`) rather than switched to an explicit file list — reason: `CLAUDE.md` documents that sources are picked up via glob and CMake must be re-run after adding/removing files; changing that convention is out of scope for a pure restructuring milestone.
- No `-D` defines, warning flags, or language-standard flags are added in this task — those belong to milestone 0002.

## Tests

Run `cmake -S . -B build` and `cmake --build build --target disasm` from repo root (this will fail until story 03.0 rewrites the root `CMakeLists.txt` to add `add_subdirectory(disasm)`; until then, verify in isolation with a throwaway `add_subdirectory(disasm)` + `project()` scratch `CMakeLists.txt`, or defer full verification to this story's `04-tests.md`). Grep every file under `disasm/src` and `disasm/include/disasm` for `#include "` to confirm zero same-directory quoted includes remain among the 5 headers listed above.

## Success criteria

- [ ] `grep -rn '#include "' disasm/src disasm/include/disasm` returns no match for any of `cpu.h`, `disasm.h`, `disasm_x86.h`, `disasm_x86_tables.h`, `misc.h`.
- [ ] `grep -rn '#include <disasm/' disasm/src disasm/include/disasm` shows exactly the 7 rewritten include lines enumerated in the Files section above.
- [ ] `disasm/CMakeLists.txt` exists and defines a target named `disasm` via `add_library`.
- [ ] A standalone build of the `disasm` target (via a scratch root `CMakeLists.txt` or once story 03.0 lands) succeeds with zero new compiler errors beyond whatever the pre-existing code already produced.
