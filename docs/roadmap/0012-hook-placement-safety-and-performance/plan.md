# Milestone 0012 - Hook Placement Safety and Performance

This is the second of three post-rewrite milestones. With milestones
0001-0010 (the full C++20 rewrite) and milestone 0011 (diagnostics) complete,
this milestone turns to `Mhook_SetHook`'s own placement and safety logic -
the three remaining "minor improvement" ideas that actually change how a
hook is placed or how safely it is placed, as opposed to milestone 0011's
purely observational additions:

1. **Hot-patch prologue fast path** - detect the Microsoft `/hotpatch`
   2-byte-NOP-sled prologue convention many hotpatchable system DLL exports
   already have, and take a cheaper, disassembly-free patch path when it is
   present, falling back to the existing full-disassembly path otherwise.
2. **Double-hook detection** - reject, cleanly and detectably, a second
   `Mhook_SetHook` call on a target that already has an active trampoline,
   instead of silently double-patching it (which today corrupts the first
   hook's trampoline chain, since nothing currently checks `g_pHooks` before
   patching).
3. **Tunable thread-suspend retry policy** - expose
   `SuspendOneThread`/`SuspendOtherThreads`'s hardcoded retry count (3) and
   sleep interval (100 ms) as an overridable, process-wide policy, defaulting
   to today's hardcoded values if never set.

All three change behavior inside `Mhook_SetHook`'s existing call graph
(`SkipJumps`/`DisassembleAndSkip`, the pre-patch state check, and
`SuspendOneThread`/`SuspendOtherThreads` respectively) without changing
`Mhook_SetHook`'s or `Mhook_Unhook`'s existing signatures - every caller
already using the C ABI or the `mhook::Hook`/`mhook::SetHook` C++20 wrapper
is unaffected except for the new, documented double-hook failure case and
(optionally) a new call to set the retry policy.

This milestone depends on the full 0001-0010 rewrite being complete, and
specifically on:

- **Milestone 0006** (finalized public API) - this milestone extends,
  but by design never changes the signature of, `Mhook_SetHook`/
  `Mhook_Unhook` in the finalized `mhook.h`; the new
  `Mhook_SetThreadSuspendRetryPolicy` entry point is added alongside it,
  following the same C ABI conventions.
- **Milestones 0005 and 0008** (test infrastructure and CI) - story 03.0's
  retry-policy tests extend the exact mock-based `FakeWin32Api`/
  `IWin32Api` seam and `CallSuspendOtherThreadsForTest` test hook milestone
  0003 (seam) and 0005 (its first real retry-logic mock tests, now in
  `tests/mock/mhook/thread_safety_tests.cpp`) already established, rather than
  inventing new test infrastructure; all new tests are picked up by the
  already-existing CI workflow with no new CI work.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-hot-patch-prologue-fast-path/README.md) | Hot-patch prologue fast path | Performance | A disassembly-free patch path taken when the `/hotpatch` pattern is detected, with the existing full-disassembly path preserved as fallback |
| [02.0](./02.0-double-hook-detection/README.md) | Double-hook detection | Safety | `Mhook_SetHook` rejects an already-hooked target cleanly instead of silently double-patching |
| [03.0](./03.0-tunable-thread-suspend-retry-policy/README.md) | Tunable thread-suspend retry policy | Configuration | `Mhook_SetThreadSuspendRetryPolicy(DWORD maxRetries, DWORD retryDelayMs)`, defaulting to today's hardcoded 3/100ms |

## Rationale

All three stories touch the same function, `Mhook_SetHook` (and, for story
03.0, the thread-safety helpers it calls), but address genuinely
independent concerns - patch-path performance, pre-patch safety validation,
and a tuning knob for an existing retry loop - so they are grouped into one
milestone by *where they land*, not because they depend on each other.
Splitting each into its own milestone would be disproportionate to this
project's own definition of "Milestone = large, strategic initiative" (see
[docs/roadmap/README.md](/docs/roadmap/README.md)); grouping them here
keeps "changes inside `Mhook_SetHook`'s placement/safety logic" as one
coherent review surface distinct from milestone 0011's purely observational
additions and milestone 0013's new batch API surface.

## Key constraints

- None of the three stories change `Mhook_SetHook`'s or `Mhook_Unhook`'s
  existing signature - `BOOL Mhook_SetHook(PVOID *ppSystemFunction, PVOID
  pHookFunction)` / `BOOL Mhook_Unhook(PVOID *ppHookedFunction)` are
  preserved verbatim, per the same ABI/source-compatibility requirement
  milestone 0006 already established and froze.
- Story 01.0's fast path must produce a trampoline that is behaviorally
  indistinguishable from the existing full-disassembly path to any caller -
  same `Mhook_Unhook` semantics, same `MHOOKS_MAX_CODE_BYTES`/
  `MHOOKS_MAX_RIPS`/`MHOOK_JMPSIZE` limits apply (though the fast path never
  approaches them, since it never needs more than the 2-byte `mov edi,edi`
  plus a jump).
- Story 02.0's double-hook rejection happens *before* any byte of the
  target function is patched - a rejected `Mhook_SetHook` call has
  absolutely no side effect, and the first, already-active hook is provably
  untouched (verified by the first hook continuing to work correctly after
  the second call's rejection).
- **Design decision - double-hook failure contract:** `Mhook_SetHook`
  returns `FALSE` with no other side effect and no new error-reporting API
  (no `Mhook_GetLastError`). This matches `Mhook_SetHook`'s existing,
  single-`BOOL` failure contract exactly - every other failure mode
  (disassembly failure, memory allocation failure, thread-suspension
  failure) already reports only `FALSE` today, so a double-hook attempt is
  documented as just one more `FALSE` case, not a new category of error
  requiring new diagnostic plumbing. A caller that needs to know *why* a
  call failed can register a callback via milestone 0011's
  `Mhook_SetLogCallback` - the double-hook check emits one `ODPRINTF`-style
  trace message identifying the collision before returning `FALSE`, giving
  diagnosability through the mechanism this roadmap already added, instead
  of growing the C ABI's return-value contract.
- **Design decision - retry-policy API shape:** `Mhook_SetThreadSuspendRetryPolicy`
  is a **global**, process-wide setting (`VOID
  Mhook_SetThreadSuspendRetryPolicy(DWORD maxRetries, DWORD retryDelayMs)`),
  not a per-call parameter on a new `Mhook_SetHookEx`. `mhook` already
  manages all of its state globally (`g_cs`, `g_pHooks`, `g_pFreeList`,
  `g_hThreadHandles`) with no precedent anywhere in the existing API for a
  per-call options struct; retry tuning is also the kind of environment
  -level knob (e.g. "this host process is known to run under a slow
  hypervisor/debugger, so retries need more headroom") a caller sets once
  at startup, not per hook. A per-call `Mhook_SetHookEx(PVOID*, PVOID,
  const MHOOK_RETRY_POLICY*)` would mean every one of this milestone's and
  milestone 0013's other stories now has two C ABI entry points to keep in
  sync instead of one, for a knob nobody has asked to vary hook-by-hook.
- Story 03.0's default values, if `Mhook_SetThreadSuspendRetryPolicy` is
  never called, are exactly today's hardcoded constants - 3 retries, 100 ms
  between them - confirmed directly against `mhook.cpp`'s `SuspendOneThread`
  (`nTries < 3`, `Sleep(100)`) before any task begins implementation.
- C++20 standard and `/W4 /WX` apply throughout.

## Non-goals

- No change to `Mhook_SetHook`/`Mhook_Unhook`'s existing signatures (covered
  above, restated here as an explicit non-goal since it is the single most
  important compatibility constraint across all three stories).
- No new error-code/`Mhook_GetLastError`-style API - the double-hook
  rejection's diagnosability comes from milestone 0011's logging callback,
  not from a new return-value contract.
- No per-call retry-policy override (`Mhook_SetHookEx` or similar) - story
  03.0 is deliberately global-only, per the design decision above.
- No change to the hot-patch fast path's trampoline *layout* beyond what is
  needed to patch the detected pattern cheaply - `MHOOKS_TRAMPOLINE`'s
  struct shape, `MHOOKS_MAX_CODE_BYTES` (32), and `MHOOKS_MAX_RIPS` (4) are
  unchanged.
- No batch/multi-hook API - that is milestone 0013's scope.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Hot-patch prologue fast path"]
  B["Story 02.0<br/>Double-hook detection"]
  C["Story 03.0<br/>Tunable thread-suspend retry policy"]
  A --> M
  B --> M
  C --> M["Milestone exit:<br/>hotpatchable targets take the disassembly-free<br/>fast path and behave identically to the full-disassembly<br/>path; a second Mhook_SetHook on an already-hooked<br/>target fails cleanly with the first hook unaffected;<br/>a custom retry count/delay is honored, defaulting<br/>to today's hardcoded 3 retries / 100ms"]
```

Depends on [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md)
(the finalized `Mhook_SetHook`/`Mhook_Unhook` signatures this milestone
extends but never changes) and
[docs/roadmap/0005-mhook-core-engine-rewrite/plan.md](/docs/roadmap/0005-mhook-core-engine-rewrite/plan.md)
/ [docs/roadmap/0008-ci-pipeline/plan.md](/docs/roadmap/0008-ci-pipeline/plan.md)
(the `IWin32Api`/`FakeWin32Api` mocking seam, `mhook_tests` target, and CI
workflow this milestone's tests plug into). Also benefits from
[docs/roadmap/0011-diagnostics-and-operational-visibility/plan.md](/docs/roadmap/0011-diagnostics-and-operational-visibility/plan.md)
(story 02.0's double-hook rejection emits its collision diagnostic through
milestone 0011's logging callback, though this milestone does not block on
0011 - the `ODPRINTF` call it adds behaves identically whether or not a
callback is ever registered). Stories 01.0, 02.0, and 03.0 are independent
of each other and may proceed in any order or in parallel.
