# Story 01.0 - Scaffold the `disasm` library layout

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

This story creates the root-level `disasm/` target: a new `disasm/src/` and `disasm/include/disasm/` directory pair, migrates all 9 existing `disasm-lib` files (`cpu.c`, `cpu.h`, `disasm.c`, `disasm.h`, `disasm_x86.c`, `disasm_x86.h`, `disasm_x86_tables.h`, `misc.c`, `misc.h`) into that pair (headers to `include/disasm/`, `.c` sources to `src/`), rewrites every internal `#include "x.h"` in those 9 files to the library-qualified `#include <disasm/x.h>` form, and adds `disasm/CMakeLists.txt` defining a standalone `disasm` static library target. File extensions are not changed (`.c` stays `.c`) — that is milestone 0004's job. This is the first story of milestone 0001 because `mhook` (story 02.0) and the root `CMakeLists.txt` (story 03.0) both depend on `disasm` already existing as a buildable, correctly-pathed target.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Create the disasm directory skeleton](01-create-disasm-directory-skeleton.md) | ⬜ Not started | 02 |
| 02 | [Migrate disasm sources and headers](02-migrate-disasm-sources-and-headers.md) | ⬜ Not started | 03 |
| 03 | [Rewrite internal includes to disasm style](03-rewrite-internal-includes-to-disasm-style.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- `disasm_x86_tables.h` is vendored opcode/operand data (per `CLAUDE.md`) with no logic of its own; it moves and gets its include rewritten identically to every other header, but its table contents are copied byte-for-byte.
- The old `mhook/disasm-lib/` directory must be fully emptied by the end of this story — no file is left behind, since story 03.0's exit criterion checks for zero source remaining under old paths.
- `disasm/CMakeLists.txt` must produce a target literally named `disasm` (not `disasm-lib`), since story 02.0's `mhook/CMakeLists.txt` links against `disasm` by that exact name.
- No `.c` -> `.cpp` rename and no code-style change beyond the include-line rewrite in task 03 — everything else in each file's body is copied verbatim.

## Files or directories created or modified by this story

- `disasm/CMakeLists.txt` (new)
- `disasm/include/disasm/cpu.h`, `disasm/include/disasm/disasm.h`, `disasm/include/disasm/disasm_x86.h`, `disasm/include/disasm/disasm_x86_tables.h`, `disasm/include/disasm/misc.h` (new, migrated)
- `disasm/src/cpu.c`, `disasm/src/disasm.c`, `disasm/src/disasm_x86.c`, `disasm/src/misc.c` (new, migrated)
- `mhook/disasm-lib/` (deleted at the end of this story, once migration is verified)
