# 01 - Identify the hotpatch byte pattern and the pipeline insertion point

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Document, precisely, the exact byte pattern this story detects and exactly
where in `Mhook_SetHook`'s existing call sequence the detection runs -
before any implementation lands in task 02.

## Design: the pattern

The Microsoft `/hotpatch` convention (documented historically for MSVC's
`/hotpatch` compiler switch and the hotpatchable subset of Windows system
DLL exports) shapes a function as:

```
[pbFunction - 5] : 90 90 90 90 90      ; 5 bytes of single-byte NOP padding
[pbFunction]     : 8B FF               ; mov edi, edi (2-byte no-op)
[pbFunction + 2] : <real function body begins here>
```

Detection, given `pSystemFunction` (the address `SkipJumps` resolves to,
i.e. after following any existing jump stubs, exactly as today):

1. Read 2 bytes at `pSystemFunction`; require them to be exactly `8B FF`
   (`mov edi, edi`).
2. Read 5 bytes at `pSystemFunction - 5`; require all 5 to be `90` (NOP).
   Before this read, confirm via `VirtualQuery` (the same Win32 call
   `BlockAlloc` already uses elsewhere in `mhook.cpp`) that
   `[pSystemFunction - 5, pSystemFunction)` lies within a committed,
   readable region of the same allocation as `pSystemFunction` itself - a
   function whose entry point sits at the very start of its containing page
   could otherwise read into an unmapped preceding page.
3. If both hold, the pattern is present and the fast path (task 02) is
   taken; otherwise, fall through to the existing
   `SkipJumps`/`DisassembleAndSkip` path, unmodified.

## Design: pipeline insertion point

`Mhook_SetHook`'s existing sequence (confirmed by reading `mhook.cpp`
directly) is, in order: `SkipJumps` (follow existing jump stubs to the real
function body) -> `DisassembleAndSkip` (find an instruction-boundary-safe
patch length >= `MHOOK_JMPSIZE`) -> trampoline allocation -> thread
suspension -> the actual byte patch -> thread resumption. The hotpatch
check is inserted **immediately after `SkipJumps`, before
`DisassembleAndSkip` is called** - it operates on the same
already-jump-resolved `pSystemFunction` `SkipJumps` produces, and either
takes the fast path's own, much narrower version of the remaining steps
(trampoline allocation sized for 2 relocated bytes instead of up to 32,
suspend, patch, resume) or calls the existing `DisassembleAndSkip` exactly
as before.

## Files

This task adds no source changes - it is a design/documentation task.
Task 02 implements the detection function (e.g. `static BOOL
DetectHotpatchPrologue(mhook::IWin32Api& api, PBYTE pSystemFunction)`) and
wires it in at the insertion point described above.

## Functions and Classes

- `DetectHotpatchPrologue` (named and implemented in task 02) - the
  function this task's design specifies the contract for.

## Constraints

- This task's pattern definition must be verifiable against a real,
  currently-hotpatchable Windows system export before task 02 is
  considered ready to implement against it (task 02 re-confirms this
  against the actual target chosen for the integration test in task 03).
- The pre-entry-point read is never attempted without a prior successful
  `VirtualQuery` bounds check, per the design above - no implementation in
  task 02 may skip this check "for simplicity."

## Success criteria

- [ ] This task's documented pattern (`8B FF` at entry, 5x `90` immediately
      before it) and insertion point (immediately after `SkipJumps`, before
      `DisassembleAndSkip`) are referenced, not re-derived, by task 02.
- [ ] A real Windows system export matching this pattern is identified by
      name (e.g. via a disassembly listing of a known hotpatchable
      `ntdll`/`kernel32` function) before task 02 begins, so task 03's
      integration test has a concrete, justified target rather than only
      synthetic byte sequences.
