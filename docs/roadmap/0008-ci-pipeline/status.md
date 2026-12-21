Tracks progress against [plan.md](plan.md). Updated as each story lands.

## Current status

| Story | Name | Status | Tests |
|-------|------|--------|-------|
| 01.0 | Static analysis and formatting CI gates | ⬜ Not started | ⬜ |

## Notes & decisions

- **2026-12-18, roadmap authored:** Milestone scoped and task-decomposed by Claude at the user's request as part of the full MhookPlus C++20 rewrite roadmap. No implementation has started.
- **2026-12-21, scope reduced (CI build-and-test pulled forward):** Per the user's explicit instruction to pull testing/CI forward into milestone 0005, this milestone's former story 01.0 (`GitHub Actions build-and-test workflow`) was deleted from here and relocated to [docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/](/docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md), so `.github/workflows/ci.yml` and its build-and-test job now get created there, right after the core engine rewrite. This milestone's former story 02.0 (`Static analysis and formatting gates`) was renumbered to 01.0, since it is now this milestone's only story; its "Depends on" now points at milestone 0005 story 06.0 instead of this milestone's own (now-deleted) story 01.0. No implementation has started.

## Task details

### Story 01.0 - Static analysis and formatting CI gates (⬜ Not started)

**Delivered:** Not yet — see [README.md](01.0-static-analysis-and-formatting-gates/README.md) for planned scope. Depends on the CI workflow already created in [docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md](/docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md).

**Tests / gate:** Not yet — see the story's final `03-tests.md` task.

## Milestone 8 - closing summary

Not yet reached. This milestone has not been started.
