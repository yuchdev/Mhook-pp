# Story 06.0 - CI pipeline: GitHub Actions build-and-test workflow

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 05.0 (the integration test target must exist so the very first CI run already exercises unit + mock + integration coverage, not just unit + mock)

## Scope

This story stands up `.github/workflows/ci.yml` (nonexistent anywhere in the repository today), triggered on `push`/`pull_request`, running on `windows-latest` GitHub-hosted runners (this project is Windows-only per `CLAUDE.md`), matrixed over `{x86, x64}` Visual Studio generator architectures and `{Debug, Release}` configurations. Each matrix leg runs:

```
cmake -S . -B build -A <arch> -DMHOOK_BUILD_TESTS=ON
cmake --build build --config <config>
ctest --test-dir build -C <config> --output-on-failure
```

(`MHOOK_BUILD_TESTS` defaults to `OFF` in the root `CMakeLists.txt`, so every CI configure step must pass it explicitly — without it, zero test targets would build and `ctest` would have nothing to run.)

This story is sequenced immediately after story 05.0, not three milestones later as the original plan had it, so that by the time this milestone's exit condition is checked, CI already exists and already runs the full test tier stack. By the time this story lands, `ctest` already covers `disasm_pp_tests` (milestone 0004), `mhook_tests` plus the standalone `win32_api_teardown_test` (milestone 0003, extended by this milestone's stories 01.0-04.0), and story 05.0's new real in-process integration test — i.e. unit, mock, **and** integration tiers are all exercised by this very first CI run. That is the whole point of relocating this story here: catching regressions in the rewritten core immediately, rather than after every later milestone has already piled more surface on top of it.

This workflow will automatically pick up milestone 0007's `mhook_e2e` end-to-end test once that milestone registers it with CTest — no new CI work is required at that point, since this story's `ctest` invocation runs every registered test unfiltered, whatever that set happens to be at the time. Milestone 0008, later, only adds narrow static-analysis/formatting jobs on top of this already-existing workflow — it does not create it.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Author the Windows build matrix workflow](01-author-windows-matrix-workflow.md) | ⬜ Not started | 02 |
| 02 | [Wire ctest execution and failure reporting](02-wire-ctest-execution-and-failure-reporting.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- `windows-latest` runners only, matrixed over `{x86, x64}` × `{Debug, Release}` (4 jobs per trigger) — no other OS and no additional configuration axis is added in this story.
- Every CMake configure step in this workflow passes `-DMHOOK_BUILD_TESTS=ON` explicitly — the flag defaults `OFF` in the real, already-merged root `CMakeLists.txt`, so omitting it would silently build zero test targets.
- The workflow must run `ctest` against the build it just produced in the same job (not a separately-triggered job), so the Visual Studio generator architecture and config used to build are guaranteed to match the ones used to test.
- Every CTest entry that exists at the time this workflow is authored must execute unfiltered — no `-R`/`-E` filter narrows the suite. At authoring time that means `disasm_pp_tests`, `mhook_tests`, `Win32Api.StaticTeardown` (the standalone `win32_api_teardown_test`), and story 05.0's new integration test; the same unfiltered invocation will pick up `mhook_e2e` automatically once milestone 0007 registers it, with zero new CI work required then.
- `--output-on-failure` (or an equivalent CTest flag) is required on the `ctest` invocation so a failing test's stderr/stdout is visible directly in the GitHub Actions job log without a separate artifact-download step.
- This story authors workflow YAML only; it does not touch `CMakeLists.txt`, source, or test files from any earlier story or milestone.

## Files or directories created or modified by this story

- `.github/workflows/ci.yml` (new)
