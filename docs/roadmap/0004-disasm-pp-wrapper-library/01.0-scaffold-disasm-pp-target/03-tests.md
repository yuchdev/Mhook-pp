# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 01.0 by proving, with observable commands, that the new `disasm-pp` target builds standalone from a clean configure and links cleanly against the unmodified `disasm` target — and, critically, that scaffolding `disasm-pp` touched nothing under `disasm/` itself. This is the single most important acceptance check in the whole milestone: the entire "wrap, don't rewrite" premise fails if `disasm/` had to change to make `disasm-pp` exist.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02.

## Functions and Classes

N/A - this is a build-and-diff verification task; it introduces no new function, class, or type.

## Tests

1. **Build verification:** From repo root, run `cmake -S . -B build` then `cmake --build build --target disasm-pp`. Expect the `disasm-pp` target to build successfully, linking against `disasm` with no unresolved symbols.
2. **Zero-touch verification on disasm:** Run `git diff -- disasm/` (or `git status --porcelain -- disasm/` if the files were never committed) and confirm it reports no changes whatsoever beyond whatever milestone 0001 already landed. This is the single most important acceptance check in the whole milestone.
3. **Full-build regression check:** Run `cmake --build build` (all targets) and confirm `disasm`, `mhook`, and `mhook-test-app` build exactly as they did before this story, since none of them yet depends on `disasm-pp`.

## Success criteria

- [ ] `cmake --build build --target disasm-pp` succeeds with zero errors.
- [ ] **`git diff -- disasm/` is empty** — zero lines of difference anywhere under `disasm/src/` or `disasm/include/disasm/` as a result of this story.
- [ ] `cmake --build build` (full build) succeeds for all four targets (`disasm`, `disasm-pp`, `mhook`, `mhook-test-app`) with `mhook`'s and `mhook-test-app`'s build output unchanged from before this story.
