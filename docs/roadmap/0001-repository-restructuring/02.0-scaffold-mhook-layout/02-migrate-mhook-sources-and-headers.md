# 02 - Migrate mhook sources and headers

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Move `mhook/mhook-lib/mhook.cpp` (915 lines) and `mhook/mhook-lib/mhook.h` (43 lines) into the new `mhook/src/` and `mhook/include/mhook/` directories created in task 01, with content unchanged (the MIT-style header — Marton Anka 2007-2008, Yurii Cherkasov 2018 — preserved verbatim). The include-line rewrite is deferred to task 03 so this task's diff is a pure move.

## Files

- **Create** `mhook/include/mhook/mhook.h`: verbatim move of `mhook/mhook-lib/mhook.h`. Content unchanged — it includes only `<Windows.h>` and declares `Mhook_SetHook` / `Mhook_Unhook`, neither of which changes in this milestone.
- **Create** `mhook/src/mhook.cpp`: verbatim move of `mhook/mhook-lib/mhook.cpp` (915 lines). Content unchanged, including its `MHOOKS_TRAMPOLINE` struct, `g_pFreeList`/`g_pHooks` globals, `BlockAlloc`/`TrampolineAlloc`, `SkipJumps`, `DisassembleAndSkip`, `FixupIPRelativeAddressing`, `SuspendOtherThreads`/`ResumeOtherThreads`, and the `ODPRINTF` debug-tracing macro gated on `_DEBUG`.
- **Delete** `mhook/mhook-lib/mhook.cpp`, `mhook/mhook-lib/mhook.h`: the old copies, once the new copies are confirmed byte-identical.

## Functions and Classes

N/A - no function, type, or signature is added, removed, or renamed; every symbol in `mhook.cpp`/`mhook.h` (the public `Mhook_SetHook`/`Mhook_Unhook` pair and every internal helper) is carried over unchanged.

## Constraints

- Use a move (`git mv`) rather than copy-then-delete so `git log --follow` traces history across the rename.
- Do not touch any `#include` line in this task — the rewrite of `mhook.cpp`'s `#include <disasm.h>` to `#include <disasm/disasm.h>` and its `#include "mhook.h"` form is task 03's sole responsibility.
- Preserve the MIT-style copyright header verbatim in both files — reason: per `CLAUDE.md`'s Licensing section.
- `_DEBUG`-gated `ODPRINTF` tracing in `mhook.cpp` is left exactly as-is; no debug/tracing behavior changes in this migration.

## Tests

Run `diff` between the pre-move `mhook/mhook-lib/mhook.cpp` / `mhook.h` (from a backup or `git show <pre-restructuring-commit>:mhook/mhook-lib/<file>`) and the new `mhook/src/mhook.cpp` / `mhook/include/mhook/mhook.h`, and confirm zero content differences.

## Success criteria

- [ ] `mhook/src/mhook.cpp` and `mhook/include/mhook/mhook.h` exist with content byte-identical to the pre-move originals.
- [ ] `mhook/mhook-lib/` contains zero files.
- [ ] `git log --follow -- mhook/src/mhook.cpp` shows history continuing from `mhook/mhook-lib/mhook.cpp`.
