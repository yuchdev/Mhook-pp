# 01 - Update clang-format and clang-tidy for C++20

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm and, where needed, extend `.clang-tidy`'s check set so the C++20-aware `modernize-*` and `cppcoreguidelines-*` rules relevant to the upcoming rewrite are active, verify `.clang-format`'s `Standard: Auto` setting correctly detects C++20 constructs once they appear, and document both in a new `docs/dev/clang_tooling.md` (referenced by `.clang-tidy`'s own header comment but not yet present in the repo).

## Files

- **Modify** `.clang-tidy`: the existing `Checks: "*,..."` wildcard already enables essentially all `cppcoreguidelines-*` and `modernize-*` checks except the explicitly negated list (`-google-readability-todo`, `-altera-*`, `-fuchsia-*` with one re-enabled exception, `-llvm-header-guard`, `-llvm-include-order`, `-llvmlibc-*`, `-misc-non-private-member-variables-in-classes`, `-modernize-use-trailing-return-type`, `-google-build-using-namespace`, `-llvm-prefer-static-over-anonymous-namespace`, `-modernize-pass-by-value`, `-bugprone-easily-swappable-parameters`, `-readability-trailing-comma`). This task's diff is expected to be small or empty in the `Checks:` line itself — its real work is confirming (by running `clang-tidy --list-checks` with this config) that no currently-excluded check would have blocked a legitimate C++20 modernization the later rewrite milestones intend to use (e.g. `modernize-use-nullptr`, `modernize-concat-nested-namespaces`, `modernize-use-override`). If any such check is found disabled for a reason that no longer applies once C++20 lands, re-enable it with an inline comment explaining why, following the file's existing comment convention at its top.
- **Modify** `.clang-format`: `Standard: Auto` (current setting) already lets clang-format infer C++20 syntax; no change is expected here beyond adding a path-ignore entry (or equivalent exclusion mechanism, e.g. a `.clang-format-ignore` file or a check-script-level glob skip) for all of `disasm/**`, unless a specific C++20 construct (e.g. concepts' `requires` clauses) is found to format poorly under the current `BasedOnStyle: Chromium`-derived settings elsewhere, in which case add the minimal targeted override.
- **Create** `docs/dev/clang_tooling.md`: documents what `.clang-tidy`'s `Checks:` wildcard-minus-exclusions set covers, why each exclusion in the header comment exists (the comment already explains each one inline — this doc restates them in prose for discoverability), and how to invoke `clang-tidy` locally against this project (compile-database generation via `cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`, then `clang-tidy -p build <file>`).
  ```markdown
  # Clang tooling

  This project enforces style via `.clang-format` and static analysis via
  `.clang-tidy`, both at repo root.

  ## clang-tidy

  Generate a compile database, then run clang-tidy against it:

  \`\`\`
  cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  clang-tidy -p build mhook/src/mhook.cpp
  \`\`\`

  See `.clang-tidy`'s own header comment for why each wildcard exclusion
  exists.

  ## clang-format

  \`\`\`
  clang-format -i <file>
  \`\`\`

  All of `disasm/` (the entire vendored, frozen disassembler library — every
  file under `disasm/src/` and `disasm/include/disasm/`, not just its
  `disasm_x86_tables.h` data tables) is excluded from both tools via a
  `disasm/**` path-ignore glob — see `scripts/check_format.sh`. `disasm-pp`
  (new, genuinely our own C++20 code, introduced in milestone 0004) is NOT
  excluded and gets full formatting/tidy treatment like `mhook` and
  `mhook-test-app`.
  ```

## Functions and Classes

N/A - this task only edits tooling configuration and adds documentation; no source code is changed.

## Constraints

- Do not remove or weaken any existing exclusion in `.clang-tidy`'s `Checks:` line without the same kind of inline rationale comment the file already uses for its current exclusions — reason: the file's own header comment states a CTest (`docs__07_clang_tooling_doc_matches_configs`) checks that the doc and configs match, so undocumented drift would break that check once it exists.
- The entire `disasm/` tree (not just `disasm_x86_tables.h`) must remain excluded from any check or format pass that would reformat or flag vendored code — reason: per the project's "wrap, don't rewrite" architecture (milestone 0004), the whole library is vendored and frozen, and should only ever change for the narrow relocation milestone 0001 already performed, never for a style or tidy pass.
- Keep `WarningsAsErrors: ''` in `.clang-tidy` unchanged in this task — turning tidy warnings into hard errors is a CI/gate decision for task 02 of this story (the check scripts), not a config-file change here.

## Tests

Run `clang-tidy --list-checks --config-file=.clang-tidy` and confirm the output includes the expected `modernize-*` and `cppcoreguidelines-*` checks and excludes exactly the documented exceptions. Run `clang-format --style=file -n <any existing source file>` (dry-run) and confirm no unexpected diff is proposed against the milestone-0001 tree, and confirm no file under `disasm/` is touched by either tool's dry run.

## Success criteria

- [ ] `clang-tidy --list-checks --config-file=.clang-tidy` output matches the documented inclusion/exclusion list with no undocumented drift.
- [ ] `docs/dev/clang_tooling.md` exists and accurately describes both tools' invocation and the vendored-library exclusion covering all of `disasm/`.
- [ ] `clang-format -n` against the current (milestone-0001) tree proposes no diff beyond what already existed before this task, confirming the format config still applies cleanly.
- [ ] Neither `clang-format` nor `clang-tidy`, run against the repo, flags or proposes changes to any file under `disasm/`.
