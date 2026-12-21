# Milestone 0013 - Batch Hooking API

This is the third and final post-rewrite milestone, and the one genuinely
new, larger public-API addition among the three - big enough on its own to
warrant full milestone treatment, unlike milestones 0011 and 0012's
smaller, grouped additions.

Today, a caller that wants to install N hooks at startup makes N separate
`Mhook_SetHook` calls, each of which runs its own
`SuspendOtherThreads`/`ResumeOtherThreads` pass - enumerating every other
thread in the process, suspending each, checking its instruction pointer,
and resuming it, all over again for every single hook. This milestone adds
`Mhook_SetHooks(MHOOK_ENTRY* pEntries, SIZE_T count)` and
`Mhook_UnhookAll(void)`, a new batch-hooking API that installs or removes N
hooks under exactly one suspend-all/resume-all pass, while leaving
`Mhook_SetHook`/`Mhook_Unhook`'s existing single-hook signature and
behavior completely untouched - `Mhook_SetHooks` is purely additive.

This milestone depends on the full 0001-0010 rewrite being complete, and
specifically on:

- **Milestone 0006** (finalized public API) - `Mhook_SetHooks`/
  `Mhook_UnhookAll` are new C ABI entry points added alongside the
  finalized `Mhook_SetHook`/`Mhook_Unhook` in `mhook.h`, and the new
  `mhook::SetHooks` C++20 wrapper extends the finalized `mhook.hpp`,
  matching the `mhook::Hook`/`mhook::SetHook` style it established exactly
  (RAII ownership, `std::expected`-based failure reporting).
- **Milestones 0005 and 0008** (test infrastructure and CI) - this
  milestone's mock tests proving the single-suspend-pass optimization use
  the existing `IWin32Api`/`FakeWin32Api` seam's call-count tracking
  (milestone 0003/0005) rather than inventing new instrumentation; every
  new test is picked up by the already-existing CI workflow with no new CI
  work.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-batch-c-abi-and-single-pass-optimization/README.md) | Batch C ABI and single-pass optimization | Interface + Performance | `MHOOK_ENTRY`, `Mhook_SetHooks`, `Mhook_UnhookAll` in `mhook.h`/`mhook.cpp`, installing/removing N hooks under exactly one suspend/resume pass |
| [02.0](./02.0-cxx20-batch-wrapper/README.md) | C++20 batch wrapper | Interface | `mhook::SetHooks`/`mhook::HookRequest` in `mhook.hpp`, idiomatic to the existing `mhook::Hook`/`mhook::SetHook` style |

## Rationale

The C ABI and its single-pass optimization are inseparable - the whole
point of `Mhook_SetHooks` is that one API call produces one suspend/resume
pass, so the design decision on partial-failure semantics (below) and the
suspend-pass implementation are one story, not two. The C++20 wrapper is
split into its own story because, exactly as in milestone 0006, it can only
be designed and implemented once the C ABI it sits on top of is finalized,
and it is tested separately from the C ABI's own test coverage.

## Key constraints

- **Design decision - partial-failure semantics: all-or-nothing.**
  `Mhook_SetHooks` either installs every entry in `pEntries` successfully
  (returns `TRUE`, all `count` hooks active) or installs none of them
  (returns `FALSE`, zero hooks from this call remain active - any entry
  already installed earlier in this same call is unwound via an internal,
  suspend-already-held unhook before the function returns). This is
  chosen over best-effort (each entry independently succeeds or fails,
  caller inspects a per-entry result array) because it is the natural
  extension of `Mhook_SetHook`'s *existing* single-hook semantics - a
  simple `BOOL`, no partial state, nothing for the caller to inspect
  -by-entry. Best-effort would require a new per-entry result type and
  would force every caller of the new batch API to handle partial success,
  a materially bigger semantic departure from "what `Mhook_SetHook` already
  means" than all-or-nothing is. A caller that specifically wants
  independent per-entry outcomes still has that option today: call
  `Mhook_SetHook` N times, exactly as before this milestone - `Mhook_SetHooks`
  is an additional, stricter-semantics option, not a replacement.
- `MHOOK_ENTRY` pairs a `PVOID*` system-function slot with a `PVOID` hook
  function, mirroring `Mhook_SetHook`'s existing per-pair contract exactly
  (`{ PVOID *ppSystemFunction; PVOID pHookFunction; }`) - no additional
  per-entry fields (no per-entry retry policy, no per-entry tag) are added
  in this milestone.
- The one-suspend-all/resume-all-pass optimization is the actual
  performance point of this API: `Mhook_SetHooks` calls
  `SuspendOtherThreads` exactly once and `ResumeOtherThreads` exactly once,
  regardless of `count`, by installing every entry's trampoline while that
  single suspension is held - verified directly via the `IWin32Api` mock
  seam's call-count tracking (asserting `createToolhelp32Snapshot`/thread
  -enumeration happens exactly once per `Mhook_SetHooks` call, not once per
  entry).
- `Mhook_SetHooks`/`Mhook_UnhookAll` reuse the existing `g_pHooks`/
  `g_pFreeList`/trampoline-allocation machinery unchanged - a hook
  installed via `Mhook_SetHooks` is indistinguishable, from
  `Mhook_Unhook`'s point of view, from one installed via `Mhook_SetHook`
  (both end up as ordinary `MHOOKS_TRAMPOLINE` entries on `g_pHooks`).
- `Mhook_UnhookAll(void)` unhooks every currently active hook process-wide
  (walks `g_pHooks` in full), regardless of whether each one was installed
  via `Mhook_SetHook` or `Mhook_SetHooks` - it is not scoped to a particular
  batch call (there is no "batch handle" concept; entries do not carry an
  opaque batch id). A caller wanting to remove only the hooks from one
  specific `Mhook_SetHooks` call keeps and `Mhook_Unhook`s each slot
  individually, exactly as today.
- `Mhook_SetHooks`'s per-entry installation loop rejects an entry targeting
  a function that is already hooked - whether by an earlier entry in the
  same batch call or by a hook installed previously via either API - and
  treats that as a failure of that entry, triggering the all-or-nothing
  unwind. This milestone's story 01.0 implements that check independently
  (it does not assume milestone 0012 story 02.0 has landed first - the
  three post-rewrite milestones are mutually independent per
  [docs/roadmap/README.md](/docs/roadmap/README.md)'s "Post-rewrite feature
  additions" framing); if milestone 0012's `g_pHooks` scan has landed by
  the time this is implemented, `Mhook_SetHooks` reuses that same internal
  check rather than duplicating it, since both ultimately call the same
  internal single-entry installation primitive (see story 01.0).
- C++20 standard and `/W4 /WX` apply throughout.

## Non-goals

- No change to `Mhook_SetHook`'s existing single-hook signature or
  behavior - it remains exactly as-is; `Mhook_SetHooks` is purely
  additive.
- No thread-pool/async hooking - batch installation is still synchronous,
  just single-pass; `Mhook_SetHooks` returns only after every entry is
  installed (or the all-or-nothing unwind completes).
- No per-entry result array / best-effort partial-success reporting - see
  the all-or-nothing design decision above.
- No per-entry retry-policy override - milestone 0012 story 03.0's
  `Mhook_SetThreadSuspendRetryPolicy` remains global and applies uniformly
  to the single suspend pass this API performs.
- No "batch handle" or scoped-unhook-by-batch concept - `Mhook_UnhookAll`
  is process-wide, per the key constraint above.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Batch C ABI and<br/>single-pass optimization"] --> B["Story 02.0<br/>C++20 batch wrapper"]
  B --> M["Milestone exit:<br/>Mhook_SetHooks installs N hooks under exactly<br/>one suspend/resume pass, all-or-nothing on failure;<br/>Mhook_UnhookAll removes every active hook;<br/>mhook::SetHooks offers the same guarantees<br/>idiomatically in C++20"]
```

Depends on [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md)
(the finalized C ABI and C++20 wrapper style this milestone extends) and
[docs/roadmap/0005-mhook-core-engine-rewrite/plan.md](/docs/roadmap/0005-mhook-core-engine-rewrite/plan.md)
/ [docs/roadmap/0008-ci-pipeline/plan.md](/docs/roadmap/0008-ci-pipeline/plan.md)
(the `IWin32Api`/`FakeWin32Api` mocking seam, `mhook_tests` target, and CI
workflow this milestone's tests plug into). This milestone does not depend
on milestone 0011 or 0012 - all three post-rewrite milestones are
mutually independent (see the "Key constraints" note on double-hook
rejection above for the one point of potential code reuse, which is not a
hard ordering dependency). Within this milestone, story 01.0 must land
before story 02.0, which wraps it.
