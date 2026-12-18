# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 by diffing the rewritten `mhook-test-app`'s manual-demo console output against the pre-rewrite baseline captured in milestone 0001's story 03.0, proving the C++20 port is behavior-preserving. This is the story's verification gate — it adds no new source, only confirms tasks 01-02 together produced a modernized binary with unchanged observable behavior.

## Files

- No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02, run against the baseline artifact captured in [docs/roadmap/0001-repository-restructuring/plan.md](/docs/roadmap/0001-repository-restructuring/plan.md)'s story 03.0 (the pre-rewrite console-output snapshot).

## Functions and Classes

N/A - this is a manual-run, console-output diff verification task; it introduces no new function, class, or type.

## Tests

1. **Build verification:** From repo root, run `cmake -S . -B build` then `cmake --build build --target mhook-test-app`. Expect a clean build with zero `/W4 /WX` warnings or errors.
2. **Manual demo run:** Run `build/.../mhook-test-app.exe` with no arguments and capture its stdout to a file.
3. **Baseline diff:** Diff the captured output against milestone 0001 story 03.0's pre-rewrite baseline snapshot, after normalizing the nondeterministic fields documented in task 02. Confirm zero substantive differences (same lines, same order, same hooked-function names and reported results).
4. **Dogfooding check:** `grep -n 'mhook::' mhook-test-app/src/mhook-test-application.cpp` and confirm at least one call site uses the `mhook.hpp` RAII wrapper (`mhook::Hook` or `mhook::SetHook`), per story 01.0's key constraints.

## Success criteria

- [ ] `cmake --build build --target mhook-test-app` succeeds with zero new warnings or errors.
- [ ] The manual-run console output, after normalizing documented nondeterministic fields, is line-for-line identical to the milestone-0001 pre-rewrite baseline.
- [ ] At least one hook installation in the rewritten source uses the `mhook.hpp` C++20 RAII wrapper rather than the raw C ABI.
- [ ] No regression in which Windows APIs are hooked or in hook/unhook ordering relative to the pre-rewrite binary.
