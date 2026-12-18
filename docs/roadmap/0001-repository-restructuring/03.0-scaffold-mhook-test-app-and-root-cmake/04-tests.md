# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and with it, milestone 0001 — by proving the full top-level build succeeds end to end from the restructured repo root, no source remains under any of the three old paths, and the test application's console output is byte-identical to the pre-restructuring baseline. This is both the story's and the milestone's exit gate.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-03 and, transitively, over stories 01.0 and 02.0.

## Functions and Classes

N/A - this is a build-and-runtime-output verification task.

## Tests

1. **Full clean build:** From repo root, run `cmake -S . -B build` then `cmake --build build --config Debug`. Expect all three targets (`disasm`, `mhook`, `mhook-test-app`) to build with no errors.
2. **Old-path cleanup check:** Run `find mhook/mhook-lib mhook/disasm-lib test-application -type f` (tolerating "No such file or directory" if a directory was removed entirely) and confirm zero files are reported under any of the three.
3. **Runtime console-output parity:** Run the built `mhook-test-app` executable and capture its stdout; diff it against the pre-restructuring baseline captured in story 03.0, task 02 (`mhook_example.exe`'s pre-move output). Expect byte-identical output (the hooked `NtOpenProcess` and Winsock calls should produce the same trace lines in the same order).
4. **Repo-root sanity:** Confirm `ls` at repo root shows `disasm/`, `mhook/`, `mhook-test-app/` as sibling directories, and that neither `test-application/` nor any `mhook/mhook-lib` / `mhook/disasm-lib` path exists any longer.

## Success criteria

- [ ] `cmake -S . -B build && cmake --build build --config Debug` succeeds with all three targets built and zero errors.
- [ ] `find mhook/mhook-lib mhook/disasm-lib test-application -type f` reports zero files (or the paths no longer exist).
- [ ] The built test app's console output is byte-identical to the captured pre-restructuring baseline.
- [ ] This completes milestone 0001's exit condition: a clean root build produces `disasm`, `mhook`, `mhook-test-app` with no source left under any old path, and the test app's behavior is unchanged.
