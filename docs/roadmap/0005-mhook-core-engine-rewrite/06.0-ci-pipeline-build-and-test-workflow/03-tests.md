# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Verify that the workflow authored in tasks 01-02 actually fails red on a real regression and passes green otherwise. Because this is a documentation-only roadmap task and no GitHub Actions run can be executed directly from it, this task documents the precise verification method to be carried out when the workflow is implemented: pushing a deliberately-breaking commit to a scratch branch and observing the resulting check run, alongside a local dry-run equivalent.

## Files

- No permanent file is created or modified by this task beyond `.github/workflows/ci.yml` itself (already authored in tasks 01-02). This task's "files" are the verification artifacts described below (a scratch branch and its check-run result), which are not committed to the repository.

## Functions and Classes

N/A - this is a CI verification task; it introduces no new function, class, or type.

## Tests

1. **Local dry-run (no GitHub Actions needed):** On a Windows machine, replicate each matrix leg locally: `cmake -S . -B build -A x64 -DMHOOK_BUILD_TESTS=ON`, `cmake --build build --config Debug`, `ctest --test-dir build -C Debug --output-on-failure`, repeating for `Win32`/`x86` and `Release`. Confirm all 4 combinations succeed, matching what the workflow would run, and that `ctest -N` lists `disasm_pp_tests`, `mhook_tests`, `Win32Api.StaticTeardown`, and story 05.0's integration test.
2. **Green-path verification (when implemented):** Push the branch containing `.github/workflows/ci.yml` to GitHub and open a pull request (or push directly, per the workflow's `on:` triggers). Confirm all 4 matrix-leg check runs complete and report success, with the `ctest` step's summary showing every registered test passed.
3. **Red-path verification (when implemented):** On a disposable scratch branch, introduce a deliberate regression — e.g. revert one of stories 01.0-04.0's fixes, or force one GoogleTest assertion to fail — push it, and confirm the corresponding GitHub Actions check run fails, with the failing test's name and `--output-on-failure` diagnostic visible in the job log. Delete the scratch branch afterward; this step is a one-time sanity check of the workflow itself, not a permanent test fixture.
4. **Matrix completeness check:** Confirm the Actions run (from step 2) shows exactly 4 `build-and-test` job instances, one per `{x86,x64}` × `{Debug,Release}` combination, each independently reporting pass/fail (`fail-fast: false` from task 01 means one leg's failure does not hide the others' results).

## Success criteria

- [ ] The local dry-run (step 1) succeeds for all 4 `{arch}` × `{config}` combinations on a Windows host, with `-DMHOOK_BUILD_TESTS=ON` producing every expected test target.
- [ ] A documented green-path GitHub Actions run (step 2) shows all 4 matrix legs passing, including story 05.0's real in-process integration test — this run is the first point in the whole roadmap where CI validates unit, mock, *and* integration coverage together.
- [ ] A documented red-path GitHub Actions run (step 3), using a deliberate scratch-branch regression, shows the corresponding check run failing with an actionable log message, and the scratch branch is deleted afterward.
- [ ] Exactly 4 independent job results are visible per workflow run, matching the matrix defined in task 01.
- [ ] Milestone 0005's exit condition — a GitHub Actions workflow builds all four root-level targets across the `{x86,x64}`×`{Debug,Release}` matrix and runs the full `ctest` suite on every push/PR — is met.
- [ ] Story 06.0's row — and the milestone's overall status — in [status.md](../status.md) is updated to `✅ Complete` only after this task's criteria are met.
