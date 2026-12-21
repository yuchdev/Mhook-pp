# 02 - Register the e2e CTest entry

**Parent story:** [README.md](README.md)
**Status:** ⬜ Not started

## Objective

Register `mhook-test-app --e2e` as a single CTest entry named `mhook_e2e`, so `ctest` can discover and run the end-to-end self-check alongside the unit/mock/integration tests already registered for `disasm` and `mhook` in milestones 0003-0006. This task only wires the existing `--e2e` mode (task 01) into the CMake/CTest graph — it adds no new application logic.

## Files

- **Modify** `mhook-test-app/CMakeLists.txt`: add the test registration. Illustrative diff (spec sketch, not committed code):

  ```cmake
  add_executable(mhook-test-app ${MHOOK_TEST_APP_SOURCES})
  target_link_libraries(mhook-test-app PRIVATE mhook ws2_32)

  # The project's single end-to-end test: launches the real compiled binary
  # against real Windows APIs, no mocks. See docs/roadmap/0007-test-app-and-e2e/
  # 03.0-scriptable-e2e-harness/README.md for why this is the only e2e test.
  add_test(NAME mhook_e2e COMMAND mhook-test-app --e2e)
  set_tests_properties(mhook_e2e PROPERTIES TIMEOUT 30)
  ```

## Functions and Classes

N/A - this task is CMake/CTest wiring only; it introduces no new C++ function, class, or type.

## Constraints

- Exactly one `add_test(...)` call is added by this task, registering `mhook_e2e`. No other new CTest entry may be added anywhere in this story or milestone, per the roadmap-wide "exactly one e2e test" requirement.
- `enable_testing()` (or the equivalent CTest-enabling call) must already be active at the point this `add_test` is evaluated — inherited from milestone 0003's test infrastructure setup at the root `CMakeLists.txt` level; this task does not re-enable it, only adds to it.
- A reasonable `TIMEOUT` property should be set so a hung hook (e.g. a thread-suspension edge case) fails the test run instead of blocking CI indefinitely — relevant because the GitHub Actions workflow already exists from milestone 0005 story 06.0 and will run this test automatically, with no new CI wiring needed.

## Success criteria

- [ ] `ctest --test-dir build -N` (list tests without running) shows exactly one test named `mhook_e2e` contributed by `mhook-test-app/CMakeLists.txt`.
- [ ] `ctest --test-dir build -R mhook_e2e --output-on-failure` runs `mhook-test-app --e2e` as a separate process and reports pass/fail based on its exit code.
- [ ] No other `add_test` call exists anywhere under `mhook-test-app/` beyond this single `mhook_e2e` registration.
