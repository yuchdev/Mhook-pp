# Story 02.0 - Double-hook detection

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started

## Scope

Add a linear scan over `g_pHooks` at the start of `Mhook_SetHook`, before
any byte is patched, checking whether `*ppSystemFunction` (or the address it
resolves to after `SkipJumps`) already has an active trampoline. Today,
nothing performs this check (confirmed via `grep -n "g_pHooks"
mhook/src/mhook.cpp` - every existing reference either walks the list for
allocation/lookup purposes inside `TrampolineAlloc`/`ListRemove` or appends
to it; none compares against a caller-supplied target before patching), so
a second `Mhook_SetHook` call on an already-hooked target silently installs
a second trampoline jumping into the first trampoline's already-patched
bytes - corrupting the first hook's chain. This story makes that case fail
cleanly instead: `Mhook_SetHook` returns `FALSE` with the already-active
hook completely untouched.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Confirm the gap and design the detection/failure contract](01-confirm-gap-and-design-failure-contract.md) | ⬜ Not started | 02 |
| 02 | [Implement the g_pHooks scan and rejection](02-implement-g-phooks-scan-and-rejection.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- The scan happens *before* `SkipJumps`/`DisassembleAndSkip`/trampoline
  allocation/thread suspension - a rejected call makes no OS call beyond
  the scan itself and `g_cs` acquisition.
- The failure contract is a plain `FALSE` return, with no new error
  -reporting API, per the design decision recorded in
  [../plan.md](../plan.md)'s `## Key constraints` - a collision also emits
  one `ODPRINTF`-style trace message identifying the already-hooked target,
  observable through milestone 0011's `Mhook_SetLogCallback` if one is
  registered.
- The comparison target is the address *after* `SkipJumps` resolves it -
  two different `ppSystemFunction` call-site pointers that both ultimately
  resolve to the same real function body (e.g. one via a direct pointer,
  one via a jump-stub import that `SkipJumps` follows to the same place)
  must both be caught, not just a literal `*ppSystemFunction ==
  *ppSystemFunction` comparison.
- The existing, first hook is provably unaffected by a rejected second call
  - verified by the first hook continuing to work correctly (hooked
  behavior still observed through it) after the second call's rejection.

## Files or directories created or modified by this story

- `mhook/src/mhook.cpp` (modified — adds the `g_pHooks` scan at the start
  of `Mhook_SetHook`, after `SkipJumps` resolves the target, before any
  patching begins)
- `tests/integration/mhook/` (modified — new test hooking a target twice and asserting
  the second call fails cleanly with the first hook still working)
