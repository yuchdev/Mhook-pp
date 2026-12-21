# 02 - Add the clang-tidy job

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Add a `clang-tidy-check` job to the CI workflow that runs `clang-tidy` against every C/C++ file changed in the current push/PR diff, using the repository's existing `.clang-tidy` configuration from milestone 0002 and the compile database produced by the project's CMake configure step, failing the job on any reported violation.

## Files

- **Modify** `.github/workflows/ci.yml` (or the `.github/workflows/lint.yml` created in task 01): illustrative shape (spec sketch, not committed YAML):

  ```yaml
    clang-tidy-check:
      runs-on: windows-latest
      steps:
        - uses: actions/checkout@v4
          with:
            fetch-depth: 0

        - name: Configure (generate compile_commands.json)
          run: cmake -S . -B build -A x64 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

        - name: Determine changed C/C++ files
          id: changed
          shell: bash
          run: |
            git diff --name-only --diff-filter=ACMR origin/${{ github.base_ref || 'master' }}... \
              -- '*.c' '*.cpp' '*.h' '*.hpp' > changed_files.txt
            cat changed_files.txt

        - name: Run clang-tidy
          shell: bash
          run: |
            if [ -s changed_files.txt ]; then
              xargs clang-tidy -p build < changed_files.txt
            else
              echo "No C/C++ files changed; skipping."
            fi
  ```

## Functions and Classes

N/A - this task is CI workflow wiring only; it introduces no C++ function, class, or type.

## Constraints

- Must use the project's existing `.clang-tidy` file (from milestone 0002) unmodified — `clang-tidy` auto-discovers it from the repository root, so no `-checks=` override is added here.
- Requires `CMAKE_EXPORT_COMPILE_COMMANDS=ON` (or an equivalent mechanism) so `clang-tidy` has an accurate compile database — this is an additional CMake configure invocation scoped to this job, separate from the build-and-test configure step milestone 0005 story 06.0 already created, and does not modify the root `CMakeLists.txt` itself (the flag is passed on the command line in CI, not hardcoded into the build).
- Scoped to changed files only, for the same reason as task 01 (avoid flagging vendored, untouched disasm table data).
- A `clang-tidy` violation fails the job; this task does not configure `clang-tidy` to only warn.

## Success criteria

- [ ] The `clang-tidy-check` job runs on every push/PR and exits nonzero when a changed file triggers a `.clang-tidy`-configured check.
- [ ] The job's CMake configure step produces `compile_commands.json` successfully before `clang-tidy` runs.
- [ ] The job exits zero when no C/C++ files changed in the diff.
- [ ] The job uses the repository's own `.clang-tidy` file, not a default or inline check list.
