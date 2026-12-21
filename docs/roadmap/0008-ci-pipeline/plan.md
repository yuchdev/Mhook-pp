# Milestone 0008 - CI Quality Gates

The core build-and-test CI pipeline was pulled forward into [docs/roadmap/0005-mhook-core-engine-rewrite/plan.md](/docs/roadmap/0005-mhook-core-engine-rewrite/plan.md) (story 06.0), so `.github/workflows/ci.yml` already builds all four root-level targets across the `{x86,x64}`×`{Debug,Release}` matrix and runs the full `ctest` suite — unit, mock, and integration — on every push and pull request, starting right after the core engine rewrite rather than at the very end of the roadmap. That gives the whole rewrite continuous validation from milestone 0005 onward, not CI bolted on as an afterthought once every other surface is finished.

This milestone is now deliberately small — "minor improvement CI gates," per the user's own framing — adding only the static-analysis (`clang-tidy`) and formatting (`clang-format`) jobs on top of the workflow milestone 0005 already created, reusing the `scripts/check_format.sh`/`.ps1` and `scripts/check_tidy.sh`/`.ps1` scripts milestone 0002 already wrote for real.

## Stories

| Story | Name | Category | Output |
|-------|------|----------|--------|
| [01.0](./01.0-static-analysis-and-formatting-gates/README.md) | Static analysis and formatting CI gates | CI | `clang-format`/`clang-tidy` jobs blocking merge on violations |

## Rationale

Every milestone before this one produces something buildable and, from milestone 0003 onward, testable, and from milestone 0005 onward that is already validated automatically by CI on every push. What was missing was the narrower, lower-stakes layer: style and static-analysis enforcement. Reusing the `.clang-format`/`.clang-tidy` configuration milestone 0002 already wrote, and the `scripts/check_format.sh`/`.ps1` and `scripts/check_tidy.sh`/`.ps1` scripts milestone 0002 already wrote for real, this milestone wires those existing checks into the existing workflow as two additional jobs — it authors no new linter configuration and creates no new workflow file.

## Non-goals

- No non-Windows CI runners (no Linux/macOS build or test jobs).
- No release/packaging/publish automation (e.g. no artifact upload, no NuGet/vcpkg packaging, no GitHub Release creation) — this milestone is lint-and-format-gate only.
- No branch-protection configuration in the GitHub repository settings — authoring the workflow jobs is in scope; enabling "require this check to pass before merge" in the repository's branch protection rules is a repository-administration action outside a documentation-only roadmap task, and is called out as a manual follow-up in this milestone's story's tests task.
- This milestone does not create `.github/workflows/ci.yml` or its build-and-test job — that already exists from milestone 0005; this milestone only adds jobs to it.

## Dependency graph

```mermaid
flowchart TD
  A["Story 01.0<br/>Static analysis and<br/>formatting CI gates"] --> M["Milestone exit:<br/>The existing CI workflow (from milestone 0005)<br/>gains a clang-format check job and a clang-tidy job;<br/>a PR with a formatting or tidy violation<br/>is blocked from merging"]
```

Depends on [docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md](/docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md) (the workflow this milestone adds jobs to) and milestone 0002 (the `.clang-format`/`.clang-tidy` configuration and `scripts/check_format.sh`/`.ps1`/`scripts/check_tidy.sh`/`.ps1` scripts this milestone reuses).
