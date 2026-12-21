Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Batch C ABI and single-pass optimization | ⬜ Not started | ⬜ |
| 02.0 | C++20 batch wrapper | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-21, roadmap authored:** Milestone added at the user's explicit
  request, as the one genuinely new, larger public-API addition among a
  separately-requested list of post-rewrite functional improvements -
  big enough alone to warrant its own milestone, unlike the smaller,
  grouped additions in milestones 0011 and 0012. The hardest open design
  question, partial-failure semantics for `Mhook_SetHooks`, was decided
  at this time: **all-or-nothing**, recorded in `plan.md`'s `## Key
  constraints`, chosen to extend `Mhook_SetHook`'s existing simple-`BOOL`,
  no-partial-state semantics rather than introducing a new per-entry
  result type. No implementation has started on this milestone.

## Task details

### Story 01.0 - Batch C ABI and single-pass optimization (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-batch-c-abi-and-single-pass-optimization/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `tests.md` task.

### Story 02.0 - C++20 batch wrapper (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-cxx20-batch-wrapper/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `tests.md` task.

## Milestone 13 - closing summary

Not yet reached. This milestone has not been started.
