# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 by proving, with observable commands, that the `disasm` target builds cleanly from its new root-level location and that no file or content was lost or altered in the move from `mhook/disasm-lib/`. This is the story's verification gate: it does not add new source, only confirms tasks 01-03 together produced a working, complete migration.

## Files

- **Create** (temporary, not committed) a pre-migration backup snapshot used only for the diff check below, e.g. a local `git show <pre-restructuring-commit>:mhook/disasm-lib/<file>` dump — not a repository artifact.
- No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-03.

## Functions and Classes

N/A - this is a build-and-diff verification task; it introduces no new function, class, or type.

## Tests

1. **Build verification:** From repo root, run `cmake -S . -B build` then `cmake --build build --target disasm`. Expect the `disasm` static library target to build with the same warnings/errors profile as the pre-restructuring `mhook` target's disasm-lib object files produced (no new warnings introduced by the move itself).
2. **Completeness diff:** For each of the 9 files, run `git show <pre-restructuring-commit>:mhook/disasm-lib/<old-name> | diff - disasm/<new-path>/<new-name>` and confirm zero output (byte-identical content) for every file.
3. **Old-path cleanup check:** Run `find mhook/disasm-lib -type f` (or equivalent) and confirm zero files remain; the directory itself may or may not still exist, but it must be empty.
4. **Include-style check:** Run `grep -rln '#include "' disasm/src disasm/include/disasm` and confirm no result references any of the 5 disasm headers by quoted same-directory form (re-confirms task 03's success criteria at the story level, in case of drift between tasks 03 and 04).

## Success criteria

- [ ] `cmake --build build --target disasm` succeeds with zero new errors.
- [ ] All 9 migrated files are byte-identical to their pre-restructuring originals (step 2 above produces empty diff output for every file).
- [ ] `mhook/disasm-lib/` contains zero files.
- [ ] No quoted same-directory `#include "x.h"` remains for any of the 5 disasm headers anywhere under `disasm/`.
