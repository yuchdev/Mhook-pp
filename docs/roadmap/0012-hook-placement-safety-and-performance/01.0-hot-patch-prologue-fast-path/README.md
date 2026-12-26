# Story 01.0 - Hot-patch prologue fast path

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Detect the Microsoft `/hotpatch` prologue convention - a 2-byte `mov
edi,edi` (bytes `8B FF`) at the function's entry point, immediately preceded
by at least 5 bytes of single-byte-NOP (`90`) padding before that entry
point - and, when present, take a cheaper patch path that skips
`DisassembleAndSkip`'s full disassembly entirely: overwrite the padding with
a 5-byte long jump (`MHOOK_JMPSIZE`) to the hook function, and overwrite the
2-byte `mov edi,edi` with a 2-byte short jump into that padding. When the
pattern is not present, `Mhook_SetHook` falls back to the existing
`SkipJumps`/`DisassembleAndSkip` path byte-for-byte, unchanged.

Many hotpatchable Windows system DLL exports (historically, functions
Microsoft designated hotpatchable in `ntdll`/`kernel32`) already carry this
exact prologue shape, so this fast path is not a synthetic optimization -
it is recognizing and exploiting a real, standard, already-common pattern.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Identify the hotpatch byte pattern and the pipeline insertion point](01-identify-hotpatch-pattern-and-pipeline-insertion-point.md) | ⬜ Not started | 02 |
| 02 | [Implement the fast path with the existing fallback preserved](02-implement-fast-path-with-fallback.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- The fast path is attempted *before* `DisassembleAndSkip` runs, inside
  `Mhook_SetHook`'s existing call sequence - if the pattern is not detected,
  control falls through to the existing `SkipJumps`/`DisassembleAndSkip`
  path exactly as it runs today, with no behavior change whatsoever to that
  path.
- A trampoline built via the fast path is indistinguishable, from
  `Mhook_Unhook`'s point of view, from one built via the full-disassembly
  path - `Mhook_Unhook` does not need to know (and is not told) which path
  installed a given trampoline.
- The fast path never approaches `MHOOKS_MAX_CODE_BYTES` (32) or
  `MHOOKS_MAX_RIPS` (4) - it relocates exactly 2 bytes (`mov edi,edi`, which
  has no operand requiring `FixupIPRelativeAddressing`) plus one jump back,
  far under either limit.
- Detecting the pattern must not read before the start of the module/page
  containing the target function in a way that could fault - task 01
  documents how the 5-byte pre-entry-point read is bounds-checked (e.g. via
  `VirtualQuery` on the preceding page, consistent with how `BlockAlloc`
  already uses `VirtualQuery` elsewhere in `mhook.cpp`).

## Files or directories created or modified by this story

- `mhook/src/mhook.cpp` (modified — adds hotpatch-pattern detection and the
  fast patch path inside `Mhook_SetHook`'s existing call sequence; no
  change to `SkipJumps`/`DisassembleAndSkip`'s existing logic)
- `tests/unit/mhook/` (modified — new unit tests with synthetic byte sequences,
  plus a real-API integration test against a hotpatchable system export)
