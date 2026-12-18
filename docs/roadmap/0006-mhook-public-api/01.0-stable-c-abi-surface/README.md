# Story 01.0 - Stable C ABI surface

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

This story finalizes `include/mhook/mhook.h` as the stable, WinAPI-style C ABI: `BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID pHookFunction)` and `BOOL Mhook_Unhook(PVOID *ppHookedFunction)`, verbatim in signature and calling convention, now implemented by milestone 0005's rewritten internals. It fixes the header's two known defects: (a) the `_M_IX86_X64` macro no-op bug — both the `_M_IX86` and `_M_X64` preprocessor branches currently `#define _M_IX86_X64`, so the macro never actually distinguishes the two architectures; (b) the Doxygen `@return` typo on `Mhook_SetHook`, which currently reads "TRUE if succef, favle otherwise" and must read "TRUE on success, FALSE otherwise."

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Finalize the C ABI header](01-finalize-c-abi-header.md) | ⬜ Not started | 02 |
| 02 | [Fix the known macro and doc defects](02-fix-known-macro-and-doc-defects.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `Mhook_SetHook`/`Mhook_Unhook`'s signatures, parameter order, return type, and calling convention are unchanged — this story fixes two specific, narrowly-scoped defects, not a redesign.
- The `_M_IX86_X64` fix requires investigating current usage across the codebase first (task 02): if nothing actually consumes the architecture distinction the macro is nominally supposed to provide, the fix may be to remove the dead macro entirely rather than make it correctly distinguish architectures — either outcome is acceptable, but the investigation must happen and its result must be recorded in task 02's notes before choosing.
- The Doxygen typo fix is a doc-only change with zero code-behavior impact — it must not be bundled with any logic change.
- Keep the MIT-style header (Marton Anka 2007-2008, Yurii Cherkasov 2018) verbatim on `mhook.h`, per `CLAUDE.md`.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.h` (modified: macro fix, Doxygen typo fix; signatures unchanged)
- `mhook/src/mhook.cpp` (modified only if the macro fix requires updating an internal consumer of `_M_IX86_X64`, discovered during task 02's investigation)
- `mhook/tests/mhook_header_tests.cpp` (new)
