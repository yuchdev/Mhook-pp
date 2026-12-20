# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out the Rust target app story. Unlike stories 01.0/02.0, there is
no CI-automated build gate here either, since no Rust toolchain is added
to CI (this milestone's non-goal, inherited from milestone 0009) — both
verification paths are manual.

## Files

- **Create** `examples/targets/rust/README.md`: exact steps — build
  `mhook` via CMake first, then `cargo build` (with whatever
  `build.rs`/manual-linking step milestone 0009 documented), then run the
  executable and observe the three dialogs plus console output, mirroring
  `examples/rust/hook_example/README.md`'s existing structure.

## Functions and Classes

N/A - documentation only.

## Tests

Manual-only verification (documented, not CI-gated):

1. Build `mhook` via the project's normal CMake flow.
2. From `examples/targets/rust/`, run `cargo build` (plus whatever linking
   step the README documents).
3. Run the produced executable and confirm the three-dialog sequence and
   console output match task 02's success criteria.

## Success criteria

- [ ] `examples/targets/rust/README.md` exists with exact, runnable
      commands for both the CMake build step and the `cargo build`/run
      step.
- [ ] Following those steps verbatim, with no other context, reproduces
      the three-dialog sequence and the single `[hook fired]` console line
      from task 02.
- [ ] Milestone `0010-cross-language-worked-examples/status.md`'s
      `## Current status` table row for Story 03.0 is updated to
      `✅ Complete` once the manual verification above has been performed
      and recorded (who ran it, on what Windows/Rust toolchain version,
      and when) in this milestone's `status.md` `## Notes & decisions`.
