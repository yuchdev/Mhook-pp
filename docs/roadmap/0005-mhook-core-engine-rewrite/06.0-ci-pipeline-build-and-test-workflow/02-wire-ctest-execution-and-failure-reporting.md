# 02 - Wire ctest execution and failure reporting

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add a `ctest` execution step to the `build-and-test` job authored in task 01, running every test registered at the time this workflow is authored — `disasm_pp_tests` (milestone 0004), `mhook_tests` and the standalone `win32_api_teardown_test` (milestone 0003, extended by this milestone's stories 01.0-04.0), and story 05.0's new real in-process integration test — for each matrix leg, with failure output surfaced directly in the GitHub Actions log. Because the invocation below applies no test filter, it will also run `mhook_e2e` automatically the moment milestone 0007 registers it with CTest, and any later test any later milestone registers — no new CI work is required then.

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

- No `-R`/`-E` filter is applied to the `ctest` invocation — every test registered anywhere in the project at the time this workflow runs must execute on every matrix leg. At authoring time that is `disasm_pp_tests`, `mhook_tests`, `Win32Api.StaticTeardown`, and story 05.0's integration test; later milestones' tests (`mhook_e2e` from milestone 0007, in particular) are picked up automatically with no change to this step.
- `--output-on-failure` is required so a failing test's captured stdout/stderr appears in the job log without a separate download step.
- A top-level `--timeout` (or per-test `TIMEOUT` properties set by the test's own registering milestone) guards against a hung test blocking the whole workflow run indefinitely.
- The step must use the same `-C ${{ matrix.config }}` value used to build, so Debug tests run against the Debug build and Release tests against the Release build within the same matrix leg.

## Success criteria

- [ ] `.github/workflows/ci.yml`'s `build-and-test` job runs `ctest --test-dir build -C <config> --output-on-failure` after the build step, for every matrix leg.
- [ ] No test filter narrows which tests execute — every registered CTest entry runs in every leg, now and as later milestones add more.
- [ ] A failing test's diagnostic output is visible directly in the Actions job log (verified per this story's `03-tests.md` dry-run check).
