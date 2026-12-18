# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 by proving, with observable commands, that the `mhook` target builds cleanly against `disasm` from its new root-level location and that no content was lost or altered in the move from `mhook/mhook-lib/`.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-03.

## Functions and Classes

N/A - this is a build-and-diff verification task.

## Tests

1. **Build verification:** From repo root (once story 03.0's root `CMakeLists.txt` lands, or via a scratch root in the interim), run `cmake -S . -B build` then `cmake --build build --target mhook`. Expect `mhook` to build and link against `disasm` with no new warnings beyond the pre-restructuring baseline.
2. **Completeness diff:** `git show <pre-restructuring-commit>:mhook/mhook-lib/mhook.cpp | diff - mhook/src/mhook.cpp` and the equivalent for `mhook.h`; confirm zero output.
3. **Old-path cleanup check:** `find mhook/mhook-lib -type f` returns zero files.
4. **Include-style check:** `grep -rn '#include <disasm.h>\|#include "mhook.h"' mhook/src` returns no match; `grep -rn '#include <disasm/disasm.h>\|#include <mhook/mhook.h>' mhook/src` shows the expected rewritten lines.

## Success criteria

- [ ] `cmake --build build --target mhook` succeeds with zero new errors.
- [ ] `mhook.cpp` and `mhook.h` are byte-identical to their pre-restructuring originals except for the two rewritten include lines in `mhook.cpp`.
- [ ] `mhook/mhook-lib/` contains zero files.
- [ ] No reference to the old `<disasm.h>` or quoted `"mhook.h"` include form remains anywhere under `mhook/src` or `mhook/include`.
