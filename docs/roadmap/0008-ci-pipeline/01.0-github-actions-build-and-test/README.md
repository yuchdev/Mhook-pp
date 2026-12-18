# Story 01.0 - GitHub Actions build-and-test workflow

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Milestones 0001-0007 (the workflow authored here is only meaningfully exercisable once the final repo layout, C++20 toolchain, test infrastructure, all three rewritten targets, and the one e2e test all exist) — see [docs/roadmap/0007-test-app-and-e2e/plan.md](/docs/roadmap/0007-test-app-and-e2e/plan.md)

## Scope

This story authors `.github/workflows/ci.yml` (or `build-and-test.yml`), a GitHub Actions workflow triggered on push and pull request, running on `windows-latest` GitHub-hosted runners (this project is Windows-only per `CLAUDE.md` — no Linux/macOS runner is needed), matrixed over `{x86, x64}` Visual Studio generator architectures and `{Debug, Release}` configurations. Each matrix leg invokes `cmake -S . -B build -A <arch>`, `cmake --build build --config <config>`, then `ctest --test-dir build -C <config> --output-on-failure` so every registered test — including the milestone-0007 `mhook_e2e` end-to-end test — runs on every push and PR. This story is sequenced first in the milestone because story 02.0's static-analysis/formatting jobs are added alongside (or as additional jobs within) this same workflow file, and need the build-and-test job's matrix structure to already exist as a pattern to follow.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Author the Windows build matrix workflow](01-author-windows-matrix-workflow.md) | ⬜ Not started | 02 |
| 02 | [Wire ctest execution and failure reporting](02-wire-ctest-execution-and-failure-reporting.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `windows-latest` runners only, matrixed over `{x86, x64}` × `{Debug, Release}` (4 jobs per trigger) — no other OS and no additional configuration axis (e.g. no clang-cl leg) is added in this story.
- The workflow must run `ctest` against the build it just produced in the same job (not a separately-triggered job), so the Visual Studio generator architecture and config used to build are guaranteed to match the ones used to test.
- Every CTest entry registered by milestones 0003-0007 must execute, including `mhook_e2e` — no test filter (`-R`/`-E`) narrows the suite in this story's `ctest` invocation.
- `--output-on-failure` (or an equivalent CTest flag) is required on the `ctest` invocation so a failing test's stderr/stdout is visible directly in the GitHub Actions job log without a separate artifact-download step.
- This story authors workflow YAML only; it does not touch `CMakeLists.txt`, source, or test files from any earlier milestone.

## Files or directories created or modified by this story

- `.github/workflows/ci.yml` (new)
