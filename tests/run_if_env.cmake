if (NOT DEFINED ENV_VAR OR NOT DEFINED TEST_EXECUTABLE)
  message(FATAL_ERROR "ENV_VAR and TEST_EXECUTABLE are required")
endif ()

if (NOT DEFINED ENV{${ENV_VAR}})
  message("MHOOK_TEST_SKIPPED: set ${ENV_VAR} to run this test")
  return()
endif ()

set(test_command "${TEST_EXECUTABLE}")
if (DEFINED TEST_ARGUMENT)
  list(APPEND test_command "${TEST_ARGUMENT}")
endif ()

execute_process(COMMAND ${test_command} RESULT_VARIABLE test_result)
if (NOT test_result STREQUAL "0")
  message(FATAL_ERROR "Test command failed with exit code ${test_result}")
endif ()
