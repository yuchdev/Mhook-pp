# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 — and with it, milestone 0002 — by proving the `MHOOK_ENABLE_ASAN` option works exactly as documented, the default build is unaffected, and all three targets still build warning-free at C++20 with the quality gates from stories 01.0 and 02.0 intact.

## Files

No permanent file is created or modified by this task; it is a verification pass over the output of tasks 01-02 and, transitively, over stories 01.0 and 02.0.

## Functions and Classes

N/A - verification task only.

## Tests

1. **ASan build:** `cmake -S . -B build-asan -DMHOOK_ENABLE_ASAN=ON && cmake --build build-asan --config Debug`; confirm success and run `mhook-test-app` from the ASan build, confirming it completes without an ASan-reported finding (or, if the existing pre-rewrite code does trigger a finding, record it in this milestone's `status.md` notes as a known issue for milestone 0005 rather than treating it as this story's own failure).
2. **Default build unaffected:** `cmake -S . -B build && cmake --build build --config Debug`; confirm the default build's compiler invocation contains no `/fsanitize=address` and its console output is unchanged from the milestone 0001 baseline.
3. **Full gate re-check:** Re-run `scripts/check_format.sh` and `scripts/check_tidy.sh` from story 02.0 against the tree after this story's `CMakeLists.txt` edits, confirming the sanitizer wiring introduced no formatting or tidy regression.
4. **Milestone exit confirmation:** With stories 01.0-03.0 all complete, confirm the milestone's exit condition as a whole: all 3 targets build at C++20, zero warnings at `/W4 /WX`, and an ASan-enabled Debug config is available and documented.

## Success criteria

- [ ] `cmake --build build-asan --config Debug` succeeds with `MHOOK_ENABLE_ASAN=ON`.
- [ ] The default (non-ASan) Debug build remains warning-free at `/W4 /WX` and behaviorally identical to the milestone 0001 baseline.
- [ ] `scripts/check_format.sh` and `scripts/check_tidy.sh` both still pass (or show no new findings attributable to this story) after the sanitizer wiring lands.
- [ ] Milestone 0002's exit condition is met: C++20 + `/W4 /WX` + documented opt-in ASan, confirmed across all three targets.
