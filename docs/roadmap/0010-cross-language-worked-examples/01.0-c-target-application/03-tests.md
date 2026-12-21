# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the C target app story with two verification paths: an
automated, CI-safe **build-only** smoke check (since `MessageBoxA` blocks
on user input, actually *running* this executable unattended on a headless
build runner is not attempted), and a documented **manual run** procedure
that a human follows to see the hook fire for real. This mirrors the
"manually build-verified" pattern milestone 0009 already used for the Rust
usage snippet, applied here for the same underlying reason (GUI
interaction, not a Rust-toolchain gap).

## Files

- **Modify** `docs/roadmap/0005-mhook-core-engine-rewrite/06.0-ci-pipeline-build-and-test-workflow/README.md`-equivalent
  CI job list is NOT modified by this task directly — instead, this task's
  own success criteria below describe the expected CI behavior once the
  workflow milestone 0005 already created is extended (a later, small
  addition to the existing matrix build, not a new job) to also build
  `mhook-example-target-c` as part of `cmake --build build` (it already
  will be, once `add_subdirectory(examples/targets/c)` is unconditional in
  the default build per task 01) — no new workflow file is created here.
- **Create** `examples/targets/c/README.md`: the manual run procedure —
  build via the project's normal CMake flow, run
  `build/examples/targets/c/<config>/mhook-example-target-c.exe`, click
  through the three dialogs, and read the console transcript alongside
  them to confirm the text changes as documented in task 02.

## Functions and Classes

N/A - this task adds documentation and relies on the existing CI build
step; no new source is introduced.

## Tests

Two gates, both required:

1. **Automated (CI-safe):** `cmake --build build` (the existing, unmodified
   top-level build invocation from the workflow milestone 0005 already
   created) must succeed with `mhook-example-target-c` as one of the built
   targets —
   this proves the example compiles and links against `mhook` cleanly on
   every push/PR, without ever executing the blocking GUI code path.
2. **Manual (human-run):** following `examples/targets/c/README.md`'s
   exact steps on a real Windows desktop session, a person sees dialog #1
   read "Original text", dialog #2 read "Hooked text!", and dialog #3 read
   "Original text" again, with the console transcript matching task 02's
   success criteria.

## Success criteria

- [ ] `mhook-example-target-c` appears in `cmake --build build`'s target
      list and builds with zero warnings under `/W4 /WX`.
- [ ] `examples/targets/c/README.md` exists and its steps, followed
      verbatim by someone with no other context, reproduce the three-dialog
      sequence described in task 02.
- [ ] Milestone `0010-cross-language-worked-examples/status.md`'s
      `## Current status` table row for Story 01.0 is updated to
      `✅ Complete` once both gates above pass.
