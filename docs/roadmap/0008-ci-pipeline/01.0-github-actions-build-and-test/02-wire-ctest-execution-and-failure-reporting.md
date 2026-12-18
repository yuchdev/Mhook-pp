# 02 - Wire ctest execution and failure reporting

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add a `ctest` execution step to the `build-and-test` job authored in task 01, running the full registered test suite — every unit, mock, and integration test from milestones 0003-0006, plus the single `mhook_e2e` end-to-end test from milestone 0007 — for each matrix leg, with failure output surfaced directly in the GitHub Actions log.

## Files

- **Modify** `.github/workflows/ci.yml`: append the test step. Illustrative shape (spec sketch, not committed YAML):

  ```yaml
        - name: Build (${{ matrix.arch }}, ${{ matrix.config }})
          run: cmake --build build --config ${{ matrix.config }}

        - name: Test (${{ matrix.arch }}, ${{ matrix.config }})
          run: >
            ctest --test-dir build
            -C ${{ matrix.config }}
            --output-on-failure
            --timeout 120
  ```

## Functions and Classes

N/A - this task is CI workflow wiring only; it introduces no C++ function, class, or type.

## Constraints

- No `-R`/`-E` filter is applied to the `ctest` invocation — every test registered anywhere in the project (`mhook_tests`, `disasm_pp_tests`, `mhook_e2e`) must run on every matrix leg.
- `--output-on-failure` is required so a failing test's captured stdout/stderr (including `mhook_e2e`'s specific failure messages from milestone 0007) appears in the job log without a separate download step.
- A top-level `--timeout` (or per-test `TIMEOUT` properties already set in earlier milestones, e.g. `mhook_e2e`'s from milestone 0007 story 02.0) guards against a hung test blocking the whole workflow run indefinitely.
- The step must use the same `-C ${{ matrix.config }}` value used to build, so Debug tests run against the Debug build and Release tests against the Release build within the same matrix leg.

## Success criteria

- [ ] `.github/workflows/ci.yml`'s `build-and-test` job runs `ctest --test-dir build -C <config> --output-on-failure` after the build step, for every matrix leg.
- [ ] No test filter narrows which tests execute — all registered CTest entries, including `mhook_e2e`, run in every leg.
- [ ] A failing test's diagnostic output is visible directly in the Actions job log (verified per story 01.0's `03-tests.md` dry-run check).
