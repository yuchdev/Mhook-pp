# 02 - Preserve manual demo mode behavior

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Confirm and, where needed, adjust the task-01 rewrite so the default, no-argument invocation of `mhook-test-app` — the "manual demo mode" a human runs and eyeballs — produces console output matching the pre-rewrite binary line-for-line in substance (timestamps or pointer-value lines that are inherently non-deterministic across runs are allowed to differ in their literal digits, but not in which lines are printed or their order). This task is the behavioral safety net between the C++20 rewrite (task 01) and the story's closeout diff (task 03): it is where any drift introduced by the rewrite gets caught and fixed before the e2e-mode story (02.0) builds on top of this file.

## Files

- **Modify** `mhook-test-app/src/mhook-test-application.cpp`: targeted fixes only, if task 01's rewrite is found to have altered output ordering, wording, or which branches execute by default. No structural rewrite here — this task is a correctness pass, not a second rewrite.

## Functions and Classes

N/A - this task does not introduce new functions or classes; it verifies and, if needed, patches the behavior of the functions already rewritten in task 01.

## Constraints

- The default invocation (no command-line arguments) must take the exact same code path as today's binary — no `--e2e` branching logic is added to the default path in this task (that arrives in story 02.0 and must be additive, never altering the no-argument path's behavior).
- Any console line that is inherently non-deterministic today (e.g. a raw pointer address, a PID, a timestamp) is identified explicitly in this task's notes so task 03's diff step knows to normalize it rather than treat it as a regression.
- No change to which functions are hooked or in what order, consistent with story 01.0's key constraints.

## Success criteria

- [ ] A manual run of the rewritten `mhook-test-app` (no arguments) on a Windows host produces console output that, after normalizing known-nondeterministic fields (pointer values, PIDs), is textually identical to a freshly captured pre-rewrite run.
- [ ] Every line present in the pre-rewrite baseline has a corresponding line in the rewritten output, and vice versa — no line was added, dropped, or reordered.
- [ ] Any intentionally-normalized nondeterministic field is documented in this task's notes (or the PR description) so task 03's diff script can account for it.
