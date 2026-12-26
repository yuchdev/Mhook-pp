add_subdirectory(unit/disasm-pp)
add_subdirectory(unit/mhook)
add_subdirectory(mock/mhook)
add_subdirectory(integration/mhook)

# The project's single end-to-end test (milestone 0007 story 03.0): CTest
# launches the real mhook-test-app binary, which hooks real Windows APIs with
# no mocks and reports pass/fail through its exit code. Add further end-to-end
# scenarios as checks inside --e2e, never as a second e2e CTest entry.
add_test(
  NAME mhook_e2e
  COMMAND
    ${CMAKE_COMMAND}
    -DENV_VAR=MHOOK_RUN_E2E_TESTS
    -DTEST_EXECUTABLE=$<TARGET_FILE:mhook-test-app>
    -DTEST_ARGUMENT=--e2e
    -P ${CMAKE_CURRENT_SOURCE_DIR}/run_if_env.cmake
)
# A hung hook (e.g. a thread-suspension edge case) fails instead of blocking CI.
set_tests_properties(
  mhook_e2e
  PROPERTIES
    TIMEOUT 30
    LABELS e2e
    SKIP_REGULAR_EXPRESSION "MHOOK_TEST_SKIPPED"
)
