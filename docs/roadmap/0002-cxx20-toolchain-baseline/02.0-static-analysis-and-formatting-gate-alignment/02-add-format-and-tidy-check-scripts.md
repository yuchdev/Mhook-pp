# 02 - Add format and tidy check scripts

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add `scripts/check_format.sh` and a `.ps1` equivalent that run `clang-format --dry-run --Werror` (or equivalent) across every tracked `.c`/`.cpp`/`.h` file except the vendored `disasm_x86_tables.h`, exiting non-zero on any violation, so formatting can be checked as a single command locally today and wired into CI later (milestone 0008). Also add a `scripts/check_tidy.sh`/`.ps1` pair invoking `clang-tidy` against the compile database.

## Files

- **Create** `scripts/check_format.sh`:
  ```bash
  #!/usr/bin/env bash
  set -euo pipefail

  files=$(git ls-files -- '*.c' '*.cpp' '*.h' ':!:**/disasm_x86_tables.h')
  status=0
  for f in $files; do
    if ! clang-format --dry-run --Werror "$f"; then
      status=1
    fi
  done
  exit $status
  ```
- **Create** `scripts/check_format.ps1` (equivalent, since this is a Windows-only project and contributors' primary shell may be PowerShell):
  ```powershell
  $ErrorActionPreference = "Stop"
  $files = git ls-files -- '*.c' '*.cpp' '*.h' ':!:**/disasm_x86_tables.h'
  $failed = $false
  foreach ($f in $files) {
    clang-format --dry-run --Werror $f
    if ($LASTEXITCODE -ne 0) { $failed = $true }
  }
  if ($failed) { exit 1 }
  ```
- **Create** `scripts/check_tidy.sh`:
  ```bash
  #!/usr/bin/env bash
  set -euo pipefail

  cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  files=$(git ls-files -- '*.c' '*.cpp' ':!:**/disasm_x86_tables.h')
  clang-tidy -p build $files
  ```
- **Create** `scripts/check_tidy.ps1` (equivalent PowerShell form, mirroring `check_format.ps1`'s structure).
- **Modify** `docs/dev/clang_tooling.md` (from task 01): add a short "Running the gate scripts" section pointing at the four new scripts.

## Functions and Classes

N/A - these are shell/PowerShell scripts, not C++ source; no function or class is introduced in the product code.

## Constraints

- Both `check_format.*` scripts must exclude `disasm_x86_tables.h` by the same mechanism (a `git ls-files` pathspec exclusion), so the exclusion stays in exactly one place conceptually even though it's duplicated across two script languages — reason: consistency with the vendored-file exclusion established in task 01.
- Scripts must exit non-zero on any violation and zero on success — reason: this is the contract milestone 0008's CI pipeline will rely on when it wires these scripts into a workflow step.
- `check_tidy.sh`/`.ps1` configuring the build with `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` is acceptable to run against the existing `build/` directory (re-running `cmake` is idempotent) rather than requiring a fresh one each time, to keep local iteration fast.
- No script modifies any source file — both are check-only (`--dry-run` for format, plain invocation for tidy, which does not auto-fix by default).

## Tests

Run `./scripts/check_format.sh` against the current tree and confirm it exits 0 (the tree is already `clang-format`-clean, since no restructuring work in milestone 0001 should have introduced a formatting violation). Run `./scripts/check_tidy.sh` and confirm it completes without a fatal tooling error (individual check findings are not expected to be exhaustively zero yet — that is this story's task 03's job to characterize, not necessarily fully resolve, since the pre-rewrite C code may trip some checks that later rewrite milestones will fix as they convert each file).

## Success criteria

- [ ] `scripts/check_format.sh` and `scripts/check_format.ps1` both exist, are executable, and exit non-zero when run against a deliberately misformatted scratch file, and exit zero against the current tree.
- [ ] `scripts/check_tidy.sh` and `scripts/check_tidy.ps1` both exist and run `clang-tidy` across all tracked `.c`/`.cpp` files excluding `disasm_x86_tables.h`.
- [ ] None of the four scripts modifies any tracked source file when run.
