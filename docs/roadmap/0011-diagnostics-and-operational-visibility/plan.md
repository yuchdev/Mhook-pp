# Milestone 0011 - Diagnostics and Operational Visibility

This is the first of three post-rewrite milestones. With the full C++20
rewrite (milestones 0001-0010) complete, `mhook` has a finalized public
surface (`Mhook_SetHook`/`Mhook_Unhook` in `mhook.h`, `mhook::Hook`/
`mhook::SetHook` in `mhook.hpp` from milestone 0006) and a modernized,
test-covered internals (`mhook.cpp`, milestone 0005) — but it is still
operationally opaque at runtime: a host process has no way to ask "how many
hooks are active right now" or "how much trampoline memory is in use," and
every internal trace message (`ODPRINTF`, routed through `odprintf` in
`mhook.cpp`) is compiled away entirely outside a `_DEBUG` build, so a
Release-configured host gets no diagnostic stream at all, ever.

This milestone adds two independent, additive capabilities that make the
library's internal state observable without changing anything about how
hooking itself behaves: a read-only introspection API (`Mhook_GetStats`) and
a pluggable, runtime-registered logging callback that lets Release builds opt
into the same trace stream `_DEBUG` builds already get. Neither story
touches `Mhook_SetHook`, `Mhook_Unhook`, trampoline placement, or thread
safety — both are pure additions observing state that already exists.

This milestone depends on the full 0001-0010 rewrite being complete, and
specifically on:

- **Milestone 0006** (finalized public API) — `Mhook_GetStats` and
  `Mhook_SetLogCallback` are new C ABI entry points added to the *finalized*
  `mhook.h`, and their C++20 wrappers (`mhook::GetStats`, `mhook::SetLogCallback`)
  extend the *finalized* `mhook.hpp` established there, matching its
  existing style (plain structs/`std::expected` where `mhook::Hook`/
  `mhook::SetHook` already set the precedent).
- **Milestones 0005 and 0008** (test infrastructure and CI) — every test this
  milestone adds extends the already-existing `mhook_tests` GoogleTest target
  and is picked up by the already-existing `.github/workflows/ci.yml`
  (building and running `ctest` on every push/PR since milestone 0005, with
  formatting/lint gates added in milestone 0008) with no new CI work required.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-hook-introspection-api/README.md) | Hook introspection API | Interface | `Mhook_GetStats` (C ABI) + `mhook::GetStats()` (C++20), read-only bookkeeping snapshot |
| [02.0](./02.0-pluggable-logging-callback/README.md) | Pluggable logging callback | Interface | `Mhook_SetLogCallback` (C ABI) + `mhook::SetLogCallback` (C++20), replacing `_DEBUG`-only tracing |

## Rationale

Both features solve the same underlying problem — mhook's internal state is
invisible to the process embedding it — from two different angles: 01.0
exposes a point-in-time snapshot of *bookkeeping* (counts, allocations),
while 02.0 exposes a continuous *event stream* (the trace messages that
already exist at every interesting call site, today thrown away outside
`_DEBUG`). Grouping them into one milestone rather than two reflects that
both are small, mutually independent, zero-behavior-change additions in the
same "operational visibility" theme — splitting them into separate
milestones would be disproportionate to this project's own definition of
"Milestone = large, strategic initiative" (see
[docs/roadmap/README.md](/docs/roadmap/README.md)).

## Key constraints

- Neither story changes `Mhook_SetHook`/`Mhook_Unhook`'s behavior, signature,
  or observable side effects in any way — both are read-only or
  logging-only additions layered on top of state that already exists.
- Both new C ABI functions follow the existing header's naming and calling
  convention (`Mhook_` prefix, `BOOL`/`VOID`-returning, `PVOID`/primitive
  parameters) rather than introducing a new convention.
- `Mhook_GetStats` reads `g_pHooks`/`g_pFreeList` under the existing `g_cs`
  critical section (the same lock `Mhook_SetHook`/`Mhook_Unhook` already take)
  — it never reads that state unlocked, and it never holds the lock for
  longer than a single snapshot copy.
- `Mhook_SetLogCallback` must be genuinely zero-cost when no callback is
  registered: every existing `ODPRINTF` call site keeps paying, at most, one
  pointer-null check before the mechanism added here, never the cost of
  formatting a message nobody will read.
- Both C++20 wrappers are implemented strictly by calling the finalized C ABI
  (`mhook.h`), never by duplicating logic — the same construction rule
  milestone 0006 established for `mhook::Hook`/`mhook::SetHook`.
- C++20 standard and `/W4 /WX` apply throughout, consistent with every prior
  milestone.

## Non-goals

- No change to hook placement, trampoline layout, or thread-safety logic —
  that is milestone 0012's scope, not this one.
- No new batch/multi-hook API — that is milestone 0013's scope.
- `Mhook_GetStats` does not expose per-hook detail (e.g. a list of every
  hooked function address) — only aggregate counts and bookkeeping totals.
  A per-hook enumeration API, if ever wanted, is a separate future
  improvement, not part of this milestone.
- `Mhook_SetLogCallback` does not add log levels, filtering, or formatting
  options — it is a single callback receiving the exact same messages
  `ODPRINTF` already produces, verbatim.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Hook introspection API<br/>(Mhook_GetStats)"]
  B["Story 02.0<br/>Pluggable logging callback<br/>(Mhook_SetLogCallback)"]
  A --> M
  B --> M["Milestone exit:<br/>Mhook_GetStats / mhook::GetStats() report accurate<br/>live counts under a controlled hook sequence;<br/>a registered log callback observes real<br/>Mhook_SetHook/Mhook_Unhook trace output<br/>with zero behavior change to hooking itself"]
```

Depends on [docs/roadmap/0006-mhook-public-api/plan.md](/docs/roadmap/0006-mhook-public-api/plan.md)
(the finalized C ABI and C++20 wrapper this milestone extends) and
[docs/roadmap/0005-mhook-core-engine-rewrite/plan.md](/docs/roadmap/0005-mhook-core-engine-rewrite/plan.md)
/ [docs/roadmap/0008-ci-pipeline/plan.md](/docs/roadmap/0008-ci-pipeline/plan.md)
(the `mhook_tests` target and CI workflow this milestone's own tests plug
into). Stories 01.0 and 02.0 are independent of each other and may proceed
in either order or in parallel.
