# 04 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 02.0 by verifying all three examples actually build and run as documented: the C and C++ examples are added to the CI matrix already running since milestone 0005 (and extended with lint gates in milestone 0008) as a compile-and-run smoke step (since they are pure MSVC/CMake and can be automated), while the Rust example is documented as manually build-verified, with the exact `cargo build`/linker-flag steps recorded, since adding a Rust toolchain to CI is explicitly out of scope per this milestone's non-goals.

## Files

- **Modify** `.github/workflows/ci.yml` (created in milestone 0005 story 06.0): add a step to the existing `build-and-test` job (or a new lightweight job) that builds and runs `hook_example_c` and `hook_example_cpp` after the main library targets, failing the workflow if either example fails to build or exits nonzero. This is the one piece of this task that touches a file outside `docs/` and `examples/` — it is CI wiring, not application source, and is scoped narrowly to adding the smoke-test step.
- No file is created for Rust CI automation — this is explicitly a non-goal for this milestone, and no Rust toolchain was added by the CI workflow milestone 0005 created or by milestone 0008's narrower lint-gate scope either.

## Functions and Classes

N/A - this is a build-and-run verification task; it introduces no new function, class, or type.

## Tests

1. **C example build-and-run:** `cmake --build build --target hook_example_c`, then run the resulting executable and confirm it prints a hook-fired message while hooked and none after `Mhook_Unhook`.
2. **C++ example build-and-run:** `cmake --build build --target hook_example_cpp`, then run the resulting executable and confirm it prints a hook-fired message while the `mhook::Hook` is in scope and none after scope exit, with no explicit unhook call in the source (re-confirms task 02's RAII claim).
3. **CI smoke-step verification (when implemented):** Confirm the modified `.github/workflows/ci.yml` builds and runs both `hook_example_c` and `hook_example_cpp` as part of a normal push/PR run, and that a deliberate breakage of either example (e.g. temporarily misspelling the hooked function name) fails that CI step — the same scratch-branch dry-run methodology as milestone 0008's own `03-tests.md` tasks.
4. **Rust example manual verification:** Following `examples/rust/hook_example/README.md` exactly — build `mhook` via CMake first, then `cargo build` (with whatever linking step the README documents) — confirm the resulting binary runs and prints the expected hook-fired / restored-behavior output. Record the exact commands used and their output as the manual verification record for this example, since it is not automated in CI.

## Success criteria

- [ ] The C and C++ examples build and run correctly, both locally and (once implemented) as a CI smoke step in `.github/workflows/ci.yml`, per steps 1-3.
- [ ] A deliberate breakage of either the C or C++ example causes the corresponding CI smoke step to fail (verified via the same scratch-branch methodology as milestone 0008).
- [ ] The Rust example builds and runs correctly following its README's documented steps exactly, with the manual verification command sequence and output recorded in this task's notes or the PR description.
- [ ] No Rust toolchain or Rust build step is added to `.github/workflows/ci.yml`.
