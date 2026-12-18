# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 by verifying the `clang-format-check` and `clang-tidy-check` jobs from tasks 01-02 actually block on a real violation and pass cleanly otherwise, using the same scratch-branch methodology as milestone 0008 story 01.0's `03-tests.md` (since this, too, cannot be executed directly from a documentation-only roadmap task).

## Files

- No permanent file is created or modified by this task beyond the workflow file(s) already authored in tasks 01-02. Verification artifacts (a scratch branch and its check-run results) are not committed.

## Functions and Classes

N/A - this is a CI verification task; it introduces no new function, class, or type.

## Tests

1. **Local dry-run (no GitHub Actions needed):** On a machine with `clang-format` and `clang-tidy` installed, run `clang-format --dry-run --Werror` and `clang-tidy -p build` against a small set of intentionally-formatted-correctly files from the repository and confirm both exit `0`.
2. **Green-path verification (when implemented):** Open a pull request with a correctly formatted, lint-clean change. Confirm both `clang-format-check` and `clang-tidy-check` report success.
3. **Red-path verification, formatting (when implemented):** On a disposable scratch branch, introduce a deliberate `.clang-format` violation (e.g. inconsistent brace placement) in a changed file, push, and confirm `clang-format-check` fails with a clear diff in the job log, while `clang-tidy-check` and `build-and-test` are unaffected. Delete the scratch branch afterward.
4. **Red-path verification, lint (when implemented):** On a disposable scratch branch, introduce a deliberate `clang-tidy`-flagged issue (e.g. a check already enabled in `.clang-tidy`, such as an unnecessary `const_cast` or a narrowing conversion), push, and confirm `clang-tidy-check` fails with the specific diagnostic in the job log. Delete the scratch branch afterward.

## Success criteria

- [ ] The local dry-run (step 1) succeeds against known-clean files.
- [ ] A documented green-path run (step 2) shows both jobs passing on a correctly formatted, lint-clean change.
- [ ] A documented red-path run (step 3) shows `clang-format-check` failing on a deliberate formatting violation, with the violation visible in the job log, and the scratch branch deleted afterward.
- [ ] A documented red-path run (step 4) shows `clang-tidy-check` failing on a deliberate lint violation, with the specific diagnostic visible in the job log, and the scratch branch deleted afterward.
