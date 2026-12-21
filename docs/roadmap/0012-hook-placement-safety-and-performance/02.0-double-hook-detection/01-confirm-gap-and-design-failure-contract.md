# 01 - Confirm the gap and design the detection/failure contract

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm, by direct inspection, that `Mhook_SetHook` today performs no
check against `g_pHooks` before patching a target, and document the exact
scan/failure contract task 02 implements.

## Confirmation

Running `grep -n "g_pHooks" mhook/src/mhook.cpp` against the current,
already-merged `mhook.cpp` shows every reference falls into one of three
categories: the declaration (`static MHOOKS_TRAMPOLINE* g_pHooks = NULL;`),
`ListPrepend(&g_pHooks, pTrampoline)` (appending a newly-installed
trampoline, inside `Mhook_SetHook`'s success path), and `ListRemove(&g_pHooks,
pTrampoline)` (inside `Mhook_Unhook`, via the existing lookup that finds a
trampoline by matching `pSystemFunction` - note this lookup exists only to
support *removal*, given an already-known-valid trampoline pointer flow;
it is not consulted by `Mhook_SetHook` before installing a new one). No
existing code path compares a `Mhook_SetHook` caller's target against the
list of already-active trampolines before patching - confirming the gap
this story closes.

## Design: detection

```c
// Inside Mhook_SetHook, immediately after SkipJumps resolves
// pSystemFunction (the real function body, past any existing jump stubs)
// and before DisassembleAndSkip or the hotpatch fast-path check
// (story 01.0) run:
EnterCriticalSection(&g_cs);
for (MHOOKS_TRAMPOLINE* p = g_pHooks; p; p = p->pNextTrampoline) {
    if (p->pSystemFunction == pSystemFunction) {
        ODPRINTF((L"mhooks: Mhook_SetHook: target %p already hooked - rejecting", pSystemFunction));
        LeaveCriticalSection(&g_cs);
        return FALSE;
    }
}
LeaveCriticalSection(&g_cs);
// ... existing DisassembleAndSkip / hotpatch fast-path / trampoline
//     allocation sequence continues unchanged below
```

The comparison uses each trampoline's own `pSystemFunction` field (already
stored, in the real `MHOOKS_TRAMPOLINE` struct, as the post-`SkipJumps`
resolved address the existing code used when it first installed that
hook) - so the comparison is apples-to-apples with the new call's own
post-`SkipJumps` `pSystemFunction`, not with a caller's possibly-different,
pre-resolution `*ppSystemFunction`.

## Design: failure contract

`Mhook_SetHook` returns `FALSE`. No new return value, no new output
parameter, no `Mhook_GetLastError`-style API - this is a deliberate design
decision, recorded in [../plan.md](../plan.md)'s `## Key constraints`:
it matches `Mhook_SetHook`'s existing single-`BOOL` failure contract (every
other failure mode - disassembly failure, allocation failure,
thread-suspension failure - already reports only `FALSE`), and
diagnosability for *why* a call failed is available through milestone
0011's `Mhook_SetLogCallback`, not through a new error-code surface.

## Files

This task adds no source changes - it is confirmation and design only.
Task 02 implements the scan and rejection exactly as designed above.

## Functions and Classes

N/A - no new functions in this task; task 02 inlines the scan directly into
`Mhook_SetHook`.

## Constraints

- The confirmation above must be re-run (`grep -n "g_pHooks"
  mhook/src/mhook.cpp`) against the actual codebase state at the time task
  02 begins, in case an intervening change (unlikely, but not assumed)
  added a check in the meantime.
- The scan's lock/unlock around the list walk is a short, bounded critical
  section held only for the walk itself - never held across
  `DisassembleAndSkip` or any later step.

## Success criteria

- [ ] The `grep` confirmation above is re-verified and its output recorded
      (or re-described) in task 02's own commit/PR description before
      implementation lands.
- [ ] Task 02's implementation matches this task's designed scan/failure
      contract exactly, or this task's file is updated first if a
      necessary adjustment is discovered.
