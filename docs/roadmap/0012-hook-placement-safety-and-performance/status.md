Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Hot-patch prologue fast path | ⬜ Not started | ⬜ |
| 02.0 | Double-hook detection | ⬜ Not started | ⬜ |
| 03.0 | Tunable thread-suspend retry policy | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-21, roadmap authored:** Milestone added at the user's explicit
  request, to turn the "minor" half of a separately-requested list of
  post-rewrite functional improvements into concrete milestones numbered
  0011+, sequenced after the full 0001-0010 rewrite rather than folded into
  it. This milestone groups the three improvements that change
  `Mhook_SetHook`'s own placement/safety logic (hot-patch fast path,
  double-hook detection, tunable retry policy), as distinct from milestone
  0011's purely observational additions and milestone 0013's new batch API.
  The double-hook failure contract (plain `FALSE`, no new error-code API)
  and the retry-policy API shape (global, not per-call) were decided and
  recorded in `plan.md`'s `## Key constraints` at this time. No
  implementation has started on this milestone.

## Task details

### Story 01.0 - Hot-patch prologue fast path (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-hot-patch-prologue-fast-path/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `tests.md` task.

### Story 02.0 - Double-hook detection (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-double-hook-detection/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `tests.md` task.

### Story 03.0 - Tunable thread-suspend retry policy (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-tunable-thread-suspend-retry-policy/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `tests.md` task.

## Milestone 12 - closing summary

Not yet reached. This milestone has not been started.
