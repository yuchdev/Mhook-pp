Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Global state and trampoline data structures | ⬜ Not started | ⬜ |
| 02.0 | Hook placement logic rewrite | ⬜ Not started | ⬜ |
| 03.0 | Trampoline memory management rewrite | ⬜ Not started | ⬜ |
| 04.0 | Thread-safety rewrite using the Win32 API seam | ⬜ Not started | ⬜ |
| 05.0 | Integration test: real in-process hooking via the existing C ABI | ⬜ Not started | ⬜ |
| 06.0 | CI pipeline: GitHub Actions build-and-test workflow | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-21, scope expanded (testing/CI pulled forward):** Per the user's explicit instruction — "Rework roadmap to implement complete unit-mock-integration C++ test coverage and CI after Milestone 4, within milestone 5. Milestone 8 should contain minor improvement CI gates." — this milestone gained two new stories: 05.0 (a real in-process integration test against the existing, unchanged `Mhook_SetHook`/`Mhook_Unhook` C ABI) and 06.0 (the GitHub Actions build-and-test workflow, relocated here from what was milestone 0008 story 01.0). Milestone 0006 keeps only its own C++20-wrapper integration test (no longer duplicating the C-ABI test now covered here), and milestone 0008 shrinks to the static-analysis/formatting CI gates only. No implementation of the relocated content has started; stories 01.0-04.0's content and status are unaffected by this change.

## Task details

### Story 01.0 - Global state and trampoline data structures (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-global-state-and-trampoline-data-structures/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 02.0 - Hook placement logic rewrite (⬜ Not started)

**Delivered:** Not yet — see [README.md](02.0-hook-placement-logic-rewrite/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `04-tests.md` task.

### Story 03.0 - Trampoline memory management rewrite (⬜ Not started)

**Delivered:** Not yet — see [README.md](03.0-trampoline-memory-management-rewrite/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 04.0 - Thread-safety rewrite using the Win32 API seam (⬜ Not started)

**Delivered:** Not yet — see [README.md](04.0-thread-safety-rewrite-using-win32-api-seam/README.md) for planned scope.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 05.0 - Integration test: real in-process hooking via the existing C ABI (⬜ Not started)

**Delivered:** Not yet — see [README.md](05.0-integration-test-via-c-abi/README.md) for planned scope. Relocated here from milestone 0006 so the C ABI's integration coverage does not wait on milestone 0006's new C++20 wrapper, which this test does not need.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

### Story 06.0 - CI pipeline: GitHub Actions build-and-test workflow (⬜ Not started)

**Delivered:** Not yet — see [README.md](06.0-ci-pipeline-build-and-test-workflow/README.md) for planned scope. Relocated here from what was milestone 0008 story 01.0, so CI exists and runs unit + mock + integration coverage immediately after the core rewrite instead of three milestones later.

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 5 - closing summary

Not yet reached. This milestone has not been started.
