# 03 - Tests

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Close out story 03.0 by proving `ctest -R mhook_e2e` passes on a clean build and, as a sanity check that the test can actually detect regressions, fails loudly (nonzero exit, clear stderr message) when the hook under test is deliberately broken. This is the milestone's overall exit gate, since milestone 0007's single deliverable — the project's one e2e test — is only proven correct once it is shown to fail on a real regression, not just to pass by default.

## Files

- No permanent file is created or modified by this task; it is a verification pass over the output of story 03.0's tasks 01-02. The "deliberate breakage" step uses a disposable, uncommitted local change (e.g. temporarily commenting out the `Mhook_SetHook` call, or forcing the hook-fired counter to never increment) that is reverted immediately after the check.

## Functions and Classes

N/A - this is a build-and-run verification task; it introduces no new function, class, or type.

## Tests

1. **Clean-build pass:** From repo root, run `cmake -S . -B build`, `cmake --build build --config Debug`, then `ctest --test-dir build -C Debug -R mhook_e2e --output-on-failure`. Expect exit code `0` and a report of 1 test passed.
2. **Deliberate-breakage fail:** Apply a local, uncommitted change that breaks the hook path exercised by `--e2e` (e.g. skip the `mhook::SetHook`/`Mhook_SetHook` call, or make the side-channel counter never increment), rebuild, and re-run `ctest --test-dir build -C Debug -R mhook_e2e --output-on-failure`. Expect a nonzero exit code and a specific stderr message identifying which assertion failed (per task 01's constraint that every failure path writes a distinct message). Revert the local change afterward — this step is a sanity check, not a committed regression.
3. **Discovery check:** Run `ctest --test-dir build -N` and confirm `mhook_e2e` is listed exactly once, and that it is the only test in the whole suite whose name or command launches a separately-compiled binary rather than calling into a test executable linked directly against `disasm`/`mhook` internals (distinguishing it from the unit/mock/integration tests of milestones 0003-0006).

## Success criteria

- [ ] `ctest --test-dir build -C Debug -R mhook_e2e --output-on-failure` exits `0` and reports 1/1 tests passed on an unmodified build.
- [ ] With the hook path deliberately broken, the same command exits nonzero and stderr names the specific failed assertion.
- [ ] `ctest --test-dir build -N` lists `mhook_e2e` exactly once, confirming no second e2e test was introduced anywhere in the roadmap so far.
