# 01 - Add the clang-format check job

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add a `clang-format-check` job to the CI workflow that runs `clang-format --dry-run --Werror` against every C/C++ file changed in the current push/PR diff, using the repository's existing `.clang-format` configuration from milestone 0002, and fails the job (and thus the PR check) on any formatting violation.

## Files

- **Modify** `.github/workflows/ci.yml` (or **Create** `.github/workflows/lint.yml`): illustrative shape (spec sketch, not committed YAML):

  ```yaml
    clang-format-check:
      runs-on: windows-latest
      steps:
        - uses: actions/checkout@v4
          with:
            fetch-depth: 0

        - name: Determine changed C/C++ files
          id: changed
          shell: bash
          run: |
            git diff --name-only --diff-filter=ACMR origin/${{ github.base_ref || 'master' }}... \
              -- '*.c' '*.cpp' '*.h' '*.hpp' > changed_files.txt
            cat changed_files.txt

        - name: Run clang-format --dry-run --Werror
          shell: bash
          run: |
            if [ -s changed_files.txt ]; then
              xargs clang-format --dry-run --Werror < changed_files.txt
            else
              echo "No C/C++ files changed; skipping."
            fi
  ```

## Functions and Classes

N/A - this task is CI workflow wiring only; it introduces no C++ function, class, or type.

## Constraints

- Must use the project's existing `.clang-format` file (from milestone 0002) unmodified — `clang-format` auto-discovers it from the repository root, so no `-style=` override is added.
- Must scope to changed files only (via a diff against the PR's base ref, or the push's previous commit), not a full-repository sweep — a full sweep would also re-flag vendored `disasm_x86_tables.h`-era files not touched by the current change.
- `--Werror` is required so any formatting diff is treated as a hard failure, not just a warning in the log.
- `disasm_x86_tables.h` and other vendored disasm-lib table data (per `CLAUDE.md`'s guidance to treat the disassembler as vendored) is only checked if it happens to appear in the changed-files diff; this task does not special-case excluding it, since in practice it should rarely be touched.

## Success criteria

- [ ] The `clang-format-check` job runs on every push/PR and exits nonzero when a changed file violates `.clang-format`'s rules.
- [ ] The job exits zero (and does not run `clang-format` at all, beyond a no-op) when no C/C++ files changed in the diff.
- [ ] The job uses the repository's own `.clang-format` file, not an inline or default style.
