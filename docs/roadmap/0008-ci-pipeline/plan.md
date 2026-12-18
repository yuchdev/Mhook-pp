# Milestone 0008 - Continuous Integration Pipeline

MhookPlus has no `.github/workflows/` directory today and no automated CI of any kind — every build and test run is manual. This milestone stands up a GitHub Actions pipeline that builds all four root-level targets (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`) and runs the full `ctest` suite — unit, mock, and integration tests from milestones 0003-0006, plus the project's single end-to-end test (`mhook_e2e`) from milestone 0007 — on every push and pull request, and adds static-analysis and formatting gates on top.

This milestone is sequenced second-to-last, validating the *whole* rewrite rather than any one piece of it: its workflow YAML could in principle be authored as soon as milestone 0003's test infrastructure exists (since `ctest` itself is runnable from that point on), but it cannot be meaningfully *exercised* — green on a correct build, red on a real regression — until milestones 0004 through 0007 have actually landed `disasm-pp`, the rewritten `mhook`, the public API, and the one e2e test it is responsible for running. It is sequenced after 0007 rather than earlier so that by the time this milestone's workflow first runs for real, there is a complete, testable artifact for it to validate; milestone 0009 (documentation) is allowed to start in parallel with this milestone's later stories once 0006/0007 land, since documentation does not depend on CI being green.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-github-actions-build-and-test/README.md) | GitHub Actions build-and-test workflow | CI | `.github/workflows/ci.yml` building the {x86,x64}×{Debug,Release} matrix and running `ctest` |
| [02.0](./02.0-static-analysis-and-formatting-gates/README.md) | Static analysis and formatting CI gates | CI | `clang-format`/`clang-tidy` jobs blocking merge on violations |

## Rationale

Every milestone before this one (0001-0007) produces something buildable and, from milestone 0003 onward, testable — but a developer still has to remember to build and run `ctest` by hand, on their own machine, with their own toolchain quirks, before every change. That is exactly the gap CI closes, and it can only meaningfully close it once there is a whole rewrite to validate: a CI pipeline that only builds `disasm-pp` (post-0004) or only runs mocked `mhook` tests (post-0006) would give false confidence while the test-app and its one real end-to-end test were still unbuilt. Placing this milestone after 0007 means the first green CI run is also the first point at which the entire rewritten project — four targets, every test tier including the real-API e2e test — has been validated together, on a clean Windows runner, independent of any one contributor's local setup.

## Key constraints

- Runners are `windows-latest` GitHub-hosted runners only — per `CLAUDE.md`, MhookPlus is Windows-only (it includes `<Windows.h>`, uses `GetProcAddress`/Toolhelp, and links `ws2_32`), so no Linux/macOS runner is added anywhere in this milestone.
- The build matrix covers both Visual Studio generator architectures (`x86`, `x64`) crossed with both configurations (`Debug`, `Release`) — 4 combinations per workflow run.
- Every registered CTest entry must run in CI, including `mhook_e2e` from milestone 0007 — this milestone must not special-case or skip the e2e test, since validating it in CI is a primary reason this milestone exists.
- `ctest --output-on-failure` (or equivalent) is used so a failing test's diagnostic output appears directly in the GitHub Actions log, not just a bare "test failed" summary.
- Static-analysis/formatting jobs reuse the `.clang-format`/`.clang-tidy` configuration already updated in milestone 0002 — this milestone does not author new linter configuration, only wires the existing configs into CI jobs.

## Non-goals

- No non-Windows CI runners (no Linux/macOS build or test jobs).
- No new test content — this milestone runs the tests already registered by milestones 0003-0007; it does not add unit, mock, integration, or e2e tests of its own.
- No release/packaging/publish automation (e.g. no artifact upload, no NuGet/vcpkg packaging, no GitHub Release creation) — this milestone is build-and-test-and-lint only.
- No second e2e test and no modification to `mhook_e2e`'s assertions — this milestone only invokes the CTest entry milestone 0007 already defined.
- No required-status-check branch-protection configuration in the GitHub repository settings — authoring the workflow YAML is in scope; enabling "require this check to pass before merge" in the repository's branch protection rules is a repository-administration action outside a documentation-only roadmap task, and is called out as a manual follow-up in story 01.0's tests task.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>GitHub Actions build-and-test workflow"] --> B["Story 02.0<br/>Static analysis and formatting CI gates"]
  B --> M["Milestone exit:<br/>CI builds all 4 targets across the<br/>{x86,x64}×{Debug,Release} matrix on Windows runners,<br/>runs the full ctest suite including mhook_e2e,<br/>and blocks merge on a formatting or clang-tidy violation"]
```
