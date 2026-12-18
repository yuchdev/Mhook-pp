# Story 02.0 - Scaffold the `mhook` library layout

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (needs the `disasm` target already present at its new root-level path, since `mhook` links against it and includes its public headers as `<disasm/x.h>`)

## Scope

This story creates the root-level `mhook/` target: a new `mhook/src/` and `mhook/include/mhook/` directory pair, migrates `mhook-lib/mhook.cpp` and `mhook-lib/mhook.h` into that pair, updates `mhook.cpp`'s internal include of the disasm header (currently `#include <disasm.h>`, a bare angle-bracket include resolved via `mhook/CMakeLists.txt`'s `include_directories(disasm-lib)`) to the new public form `#include <disasm/disasm.h>`, and adds `mhook/CMakeLists.txt` defining a standalone `mhook` static library target that depends on the `disasm` target from story 01.0. Note that `mhook.h` itself only includes `<Windows.h>` — it has no disasm dependency to rewrite; only `mhook.cpp`'s internal includes change.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create the mhook directory skeleton](01-create-mhook-directory-skeleton.md) | ⬜ Not started | 02 |
| 02 | [Migrate mhook sources and headers](02-migrate-mhook-sources-and-headers.md) | ⬜ Not started | 03 |
| 03 | [Update includes to disasm public header](03-update-includes-to-disasm-public-header.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- `mhook.h` includes only `<Windows.h>` today — there is no disasm include inside it to rewrite; only `mhook.cpp`'s three internal includes (`<Windows.h>`, `<tlhelp32.h>`, `<stdio.h>`, `<disasm.h>`, `"mhook.h"`) are candidates for rewriting, and of those only the `<disasm.h>` and `"mhook.h"` lines change form.
- The old `mhook/mhook-lib/` directory must be fully emptied by the end of this story.
- `mhook/CMakeLists.txt` must define a target literally named `mhook` and must declare a dependency on the `disasm` target (via `target_link_libraries(mhook PUBLIC disasm)` or equivalent) — reason: story 03.0's `mhook-test-app` target links against `mhook` and transitively needs `disasm`'s symbols and include path.
- No logic change inside `mhook.cpp` — the 915-line file's trampoline/hooking logic, `MHOOKS_TRAMPOLINE` struct, and all internal functions (`SkipJumps`, `DisassembleAndSkip`, `FixupIPRelativeAddressing`, `SuspendOtherThreads`, `ResumeOtherThreads`, etc.) move verbatim except for the include-line rewrite in task 03.

## Files or directories created or modified by this story

- `mhook/CMakeLists.txt` (new, replacing the old `mhook/CMakeLists.txt` which previously globbed `disasm-lib/*` and `mhook-lib/*`)
- `mhook/include/mhook/mhook.h` (new, migrated)
- `mhook/src/mhook.cpp` (new, migrated)
- `mhook/mhook-lib/` (deleted at the end of this story, once migration is verified)
- `mhook/disasm-lib/` (already removed by story 01.0; this story's `mhook/CMakeLists.txt` rewrite stops referencing it)
