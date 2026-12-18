# Milestone 0001 - Repository Restructuring to Root-Level Targets

MhookPlus currently nests all three build targets under non-obvious paths (`mhook/disasm-lib`, `mhook/mhook-lib`, `test-application`) with no `include/` vs `src/` separation and no per-target `CMakeLists.txt` for the disassembler. This milestone moves each target to a root-level directory (`disasm/`, `mhook/`, `mhook-test-app/`) with a uniform `src/` + `include/{name}/` layout, so consumers include public headers as `<disasm/x.h>` / `<mhook/mhook.h>` instead of reaching into another target's source tree. It is a pure move: no logic changes, no language-standard changes, no renamed symbols — only file locations, include paths, and the CMake build graph change.

This milestone is sequenced first because every later milestone (C++20 toolchain, test infrastructure, the disasm/mhook/test-app rewrites, CI, docs) assumes the final directory layout already exists. Doing the move before any logic rewrite keeps the diff reviewable: a restructuring-only change can be verified by byte-identical binary behavior, whereas mixing it with logic changes would make that verification meaningless.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-scaffold-disasm-layout/README.md) | Scaffold the `disasm` library layout | Restructuring | Root-level `disasm/` target with `src/` + `include/disasm/` |
| [02.0](./02.0-scaffold-mhook-layout/README.md) | Scaffold the `mhook` library layout | Restructuring | Root-level `mhook/` target with `src/` + `include/mhook/`, depending on `disasm` |
| [03.0](./03.0-scaffold-mhook-test-app-and-root-cmake/README.md) | Scaffold `mhook-test-app` and rewrite root CMake | Restructuring | Root-level `mhook-test-app/` target; root `CMakeLists.txt` wired to all three new targets |

## Rationale

Without this milestone, the C++20 rewrite (milestones 0004-0007) would have to simultaneously juggle file moves and logic changes, making every later diff harder to review and harder to bisect if a regression appears. The current layout also actively blocks milestone 0003's per-library test targets: there is no `disasm/CMakeLists.txt` to attach a `disasm/tests/` directory to, since `disasm-lib/` today is only ever glob-included by `mhook/CMakeLists.txt`. Restructuring first means every subsequent milestone operates on the target shape it will ship with, and this move is independently verifiable (identical console output) without touching any of the logic those later milestones care about.

## Key constraints

- This is a non-behavior-changing move: no function signature, no algorithm, no struct layout, and no exported symbol may change as a result of this milestone's work.
- File extensions are not renamed in this milestone. `disasm-lib`'s `.c`/`.h` files keep the `.c`/`.h` extension when they land under `disasm/src/` and `disasm/include/disasm/` — the `.c` -> `.cpp` decision belongs to milestone 0004.
- Every internal `#include "x.h"` (same-directory, quoted) becomes `#include <disasm/x.h>` or `#include <mhook/mhook.h>` (angle-bracket, library-qualified) so that the `-I` root is always each library's own `include/` directory, per the target layout in this document's context.
- `disasm_x86_tables.h` is vendored opcode/operand data with zero logic (per `CLAUDE.md`); it still moves like every other disasm-lib header, but its contents are copied verbatim with no reformatting.
- The root `CMakeLists.txt`'s `cmake_minimum_required(VERSION 3.0)` and `project(mhook)` lines are not touched in this milestone — only the `add_subdirectory(...)` lines change, in story 03.0.
- Mhook files keep their MIT-style header (Marton Anka 2007-2008, Yurii Cherkasov 2018) verbatim when moved; disasm-lib files keep their Matt Conover 2003 copyright header verbatim when moved.

## Non-goals

- No C++20 language-standard adoption (milestone 0002).
- No `.c` -> `.cpp` renames or any C-to-C++ logic conversion (milestone 0004).
- No new test framework or test target wiring (milestone 0003).
- No CI pipeline changes — there is no `.github/workflows/` today and none is added here (milestone 0008).
- No change to the public `Mhook_SetHook` / `Mhook_Unhook` signatures or to any disasm function signature.
- No behavioral change to the test application's hooking demo (`NtOpenProcess`, Winsock calls) beyond the include paths needed to build it from its new location.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Scaffold disasm layout"] --> B["Story 02.0<br/>Scaffold mhook layout"]
  B --> C["Story 03.0<br/>Scaffold mhook-test-app + root CMake"]
  C --> M["Milestone exit:<br/>clean root build produces disasm, mhook, mhook-test-app<br/>with no source left under old paths;<br/>test app console output unchanged"]
```
