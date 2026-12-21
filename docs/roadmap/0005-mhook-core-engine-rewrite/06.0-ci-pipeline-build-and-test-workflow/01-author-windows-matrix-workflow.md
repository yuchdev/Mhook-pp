# 01 - Author the Windows build matrix workflow

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Author `.github/workflows/ci.yml` with a `build-and-test` job triggered on `push` and `pull_request`, running on `windows-latest`, matrixed over `arch: [x86, x64]` and `config: [Debug, Release]`, that checks out the repository and configures the CMake build for each matrix leg using the correct Visual Studio generator architecture flag and `-DMHOOK_BUILD_TESTS=ON`. This task establishes the workflow file and its build step; task 02 adds the `ctest` execution step on top of the same job.

## Files

- **Create** `.github/workflows/ci.yml`: illustrative shape (spec sketch, not committed YAML):

  ```yaml
  name: CI

  on:
    push:
      branches: ["**"]
    pull_request:

  jobs:
    build-and-test:
      runs-on: windows-latest
      strategy:
        fail-fast: false
        matrix:
          arch: [x86, x64]
          config: [Debug, Release]
      steps:
        - uses: actions/checkout@v4

        - name: Configure (${{ matrix.arch }}, ${{ matrix.config }})
          run: >
            cmake -S . -B build
            -A ${{ matrix.arch == 'x86' && 'Win32' || 'x64' }}
            -DMHOOK_BUILD_TESTS=ON

        - name: Build (${{ matrix.arch }}, ${{ matrix.config }})
          run: cmake --build build --config ${{ matrix.config }}

        # ctest execution step added in task 02
  ```

## Functions and Classes

N/A - this task authors CI workflow YAML only; it introduces no C++ function, class, or type.

## Constraints

- The Visual Studio generator architecture flag must map `x86` -> `Win32` and `x64` -> `x64`, matching the `-A` values CMake's Visual Studio generator actually accepts (per the top-level `CMakeLists.txt` usage documented in `CLAUDE.md`: `cmake -S . -B build -A x64` or `-A Win32`).
- `-DMHOOK_BUILD_TESTS=ON` is required on every configure invocation in this workflow. The real, already-merged root `CMakeLists.txt` defines `option(MHOOK_BUILD_TESTS "Build GoogleTest-based unit/mock test targets" OFF)` defaulting to `OFF` — omitting the flag here would configure a build with zero test targets, and `ctest` in task 02 would have nothing to run.
- `fail-fast: false` (or equivalent) is set so a failure in one matrix leg does not cancel the others — all 4 legs' results should be visible for every run.
- The workflow triggers on every push (all branches) and every pull request, per this milestone's exit condition ("a GitHub Actions workflow builds all four targets ... on every push/PR").
- No `ctest` invocation is added in this task — that is task 02's responsibility, kept separate so this task's success criteria can be verified (build-only) independently.

## Success criteria

- [ ] `.github/workflows/ci.yml` exists and is valid YAML (verifiable with `python -c "import yaml, sys; yaml.safe_load(open('.github/workflows/ci.yml'))"` or the GitHub CLI's `gh workflow view` / `actions/workflows` linter, run locally).
- [ ] The workflow defines a 4-way matrix (`{x86,x64}` × `{Debug,Release}`) under a job that runs on `windows-latest`.
- [ ] The job's steps configure (with `-DMHOOK_BUILD_TESTS=ON`) and build the project with the correct `-A` flag for each `arch` value and the correct `--config` for each `config` value.
- [ ] The workflow is triggered by both `push` and `pull_request` events.
