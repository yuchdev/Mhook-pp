# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 by proving the updated `.clang-format`/`.clang-tidy` configs apply cleanly against the milestone-0001 tree, the new check scripts run end to end, and the documentation accurately describes both tools.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02.

## Functions and Classes

N/A - verification task only.

## Tests

1. **Format gate:** Run `scripts/check_format.sh` (and, on a Windows host, `scripts/check_format.ps1`) against the full tree and confirm exit code 0.
2. **Tidy gate (informational, not required to be a clean pass yet):** Run `scripts/check_tidy.sh` and capture its output; confirm it completes without a crash/tooling error. Record any findings against the pre-rewrite `disasm`/`mhook` C code as expected pre-existing noise, not a blocker for this milestone — the C++20 rewrite milestones (0004+) are where those findings get addressed as each file converts.
3. **Vendored-file exclusion check:** Confirm `disasm_x86_tables.h` is excluded from both `check_format.sh`'s and `check_tidy.sh`'s file lists (`git ls-files ... | grep disasm_x86_tables.h` should show it matched by the base pathspec, but each script's own filtered variable should exclude it — verify by adding a temporary debug print or by diffing the script's resolved file list against `git ls-files`).
4. **Documentation accuracy:** Confirm `docs/dev/clang_tooling.md` command examples (the `cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON` + `clang-tidy -p build` sequence) actually produce a usable compile database and successfully invoke `clang-tidy` on at least one file.

## Success criteria

- [ ] `scripts/check_format.sh` exits 0 against the current tree.
- [ ] `scripts/check_tidy.sh` runs to completion without a tooling-level failure (crash, missing compile database, etc.).
- [ ] `disasm_x86_tables.h` is confirmed excluded from both gate scripts' file lists.
- [ ] The commands documented in `docs/dev/clang_tooling.md` work as written when run from repo root.
