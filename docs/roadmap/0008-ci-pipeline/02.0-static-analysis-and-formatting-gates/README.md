# Story 02.0 - Static analysis and formatting CI gates

**Parent milestone:** [plan.md](../plan.md)
**Status:** ⬜ Not started
**Depends on:** Story 01.0 (adds jobs to the same workflow file/pattern established there) and milestone 0002 (reuses the `.clang-format`/`.clang-tidy` configs updated there) — see [README.md](../01.0-github-actions-build-and-test/README.md)

## Scope

This story adds two more jobs to the CI workflow (either within `.github/workflows/ci.yml` or as separate workflow files) running `clang-format --dry-run --Werror` against the changed files in a push/PR, and `clang-tidy` against the same changed files, reusing the `.clang-format`/`.clang-tidy` configuration files updated in milestone 0002. Either violation fails the corresponding job and blocks the PR check, giving MhookPlus its first automated style/lint gate alongside the build-and-test job from story 01.0.

## Tasks

| #  | Document | Status | Blocks |
|----|----------|--------|--------|
| 01 | [Add the clang-format check job](01-add-clang-format-check-job.md) | ⬜ Not started | 02 |
| 02 | [Add the clang-tidy job](02-add-clang-tidy-job.md) | ⬜ Not started | 03 |
| 03 | [Tests](03-tests.md) | ⬜ Not started | - |

## Key constraints

- Both jobs reuse the existing `.clang-format` and `.clang-tidy` configuration files from milestone 0002 verbatim — this story does not introduce new formatting or lint rules, only CI enforcement of the rules that already exist.
- Both jobs run on `windows-latest` for consistency with story 01.0's build-and-test job (clang-format/clang-tidy binaries are available via the LLVM toolchain installable on the Windows runner image, or via a pinned LLVM install step) — no separate Linux runner is introduced solely for linting.
- Both jobs scope their checks to the files actually changed in the push/PR diff (not the whole repository, which would also flag the vendored `disasm_x86_tables.h`-adjacent files or any other pre-existing code not touched by the change) — consistent with `CLAUDE.md`'s guidance to treat the disassembler as vendored and avoid unrelated churn.
- A violation in either job fails that job's check run, giving the PR a red status, but does not need to block the `build-and-test` job from running — the jobs are independent.

## Files or directories created or modified by this story

- `.github/workflows/ci.yml` (modified: two new jobs), or new sibling workflow files such as `.github/workflows/lint.yml` if split out for clarity
