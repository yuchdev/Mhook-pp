# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the C++ target app story with the same two-gate verification
pattern as story 01.0: an automated build-only smoke check, plus a
documented manual run procedure.

## Files

- **Create** `examples/targets/cpp/README.md`: manual run procedure,
  mirroring `examples/targets/c/README.md`'s structure, with the one
  behavioral note specific to this target — the hook is removed
  automatically via RAII, not by an explicit call, so the console
  transcript's "Hook scope exited..." line is the thing to look for.

## Functions and Classes

N/A - documentation only; relies on the existing CI build step.

## Tests

Same two gates as story 01.0's `03-tests.md`:

1. **Automated (CI-safe):** `cmake --build build` succeeds with
   `mhook-example-target-cpp` as a built target.
2. **Manual (human-run):** following `examples/targets/cpp/README.md`,
   a person observes the three-dialog sequence and the automatic-unhook
   console line.

## Success criteria

- [ ] `mhook-example-target-cpp` appears in `cmake --build build`'s
      target list and builds with zero warnings under `/std:c++20 /W4 /WX`.
- [ ] `examples/targets/cpp/README.md` exists and its steps reproduce the
      sequence described in task 02.
- [ ] Milestone `0010-cross-language-worked-examples/status.md`'s
      `## Current status` table row for Story 02.0 is updated to
      `✅ Complete` once both gates above pass.
