# Story 01.0 - Batch C ABI and single-pass optimization

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Add `MHOOK_ENTRY`, `Mhook_SetHooks(MHOOK_ENTRY* pEntries, SIZE_T count)`,
and `Mhook_UnhookAll(void)` to the C ABI, and refactor `mhook.cpp`'s
internals so a single `SuspendOtherThreads`/`ResumeOtherThreads` pass
covers every entry in one `Mhook_SetHooks` call, instead of each entry
paying for its own pass (which is what N separate `Mhook_SetHook` calls
would cost today). Implements the all-or-nothing partial-failure semantics
decided in [../plan.md](../plan.md)'s `## Key constraints`.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Design MHOOK_ENTRY, Mhook_SetHooks, and the all-or-nothing contract](01-design-mhook-entry-and-semantics.md) | ⬜ Not started | 02 |
| 02 | [Implement the single-pass suspend/resume batch install](02-implement-single-pass-batch-install.md) | ⬜ Not started | 03 |
| 03 | [Implement Mhook_UnhookAll](03-implement-unhook-all.md) | ⬜ Not started | 04 |
| 04 | [Tests](04-tests.md) | ⬜ Not started | - |

## Key constraints

- `Mhook_SetHooks` calls `SuspendOtherThreads` exactly once and
  `ResumeOtherThreads` exactly once per call, regardless of `count` - this
  is the actual performance point of the API and is directly verified
  (not just implied) by the tests in task 04 via the `IWin32Api` mock
  seam's call-count tracking.
- All-or-nothing: any entry's failure (disassembly failure, allocation
  failure, double-hook collision, thread-suspension failure on an
  individual entry's patch write) causes every entry already installed
  earlier in the same `Mhook_SetHooks` call to be unwound before the
  function returns `FALSE` - zero hooks from a failed call remain active.
- `Mhook_SetHook`'s existing single-hook body is refactored to share its
  per-entry installation logic with `Mhook_SetHooks`'s loop (e.g. an
  internal `MhookInstallOneEntryLocked` called by both, with
  `Mhook_SetHook` becoming `SuspendOtherThreads` + one call to it +
  `ResumeOtherThreads`) - this refactor must not change `Mhook_SetHook`'s
  observable behavior in any way, verified by every existing `mhook_tests`
  case continuing to pass unmodified.
- `MHOOK_ENTRY` has exactly two fields, mirroring `Mhook_SetHook`'s
  existing per-pair contract - no additional per-entry fields.

## Files or directories created or modified by this story

- `mhook/include/mhook/mhook.h` (modified — adds `MHOOK_ENTRY`,
  `Mhook_SetHooks`, `Mhook_UnhookAll`)
- `mhook/src/mhook.cpp` (modified — extracts the shared per-entry
  installation primitive from `Mhook_SetHook`'s existing body; implements
  `Mhook_SetHooks`'s single-pass loop and all-or-nothing unwind;
  implements `Mhook_UnhookAll`)
- `tests/mock/mhook/` and `tests/integration/mhook/` (modified — mock and
  integration tests covering N-hook install, exactly-one-suspend-pass
  verification, and deliberately-failing-entry unwind behavior)
