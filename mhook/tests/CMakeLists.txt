set(TARGET mhook_tests)

add_executable(${TARGET}
  smoke_test.cpp
  fake_win32_api.cpp
  suspend_other_threads_mock_test.cpp
  trampoline_struct_tests.cpp
  hook_placement_tests.cpp
  trampoline_alloc_tests.cpp
)
target_link_libraries(${TARGET} PRIVATE mhook GTest::gtest_main GTest::gmock)
# Tests call mhook internals through the private header mhook/src/mhook_internal.h.
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)

# Same warnings-as-errors gate as the product targets (milestone 0002).
if (MSVC)
  target_compile_options(${TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()

# Opt-in MSVC AddressSanitizer, Debug only (docs/dev/sanitizers.md). Mirrors
# mhook-test-app: instrumented objects ignore incremental linking (LNK4300).
if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
  target_link_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
endif ()

include(GoogleTest)
# PRE_TEST: enumerate test cases when ctest runs, not as a post-build step, so
# building never needs to launch the binary (an ASan build would otherwise need
# the ASan runtime DLL on PATH just to build).
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST)

add_executable(win32_api_teardown_test win32_api_teardown_test.cpp)
target_link_libraries(win32_api_teardown_test PRIVATE mhook)
if (MSVC)
  target_compile_options(win32_api_teardown_test PRIVATE /W4 /WX)
else ()
  target_compile_options(win32_api_teardown_test PRIVATE -Wall -Wextra -Werror)
endif ()
if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(win32_api_teardown_test PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
  target_link_options(win32_api_teardown_test PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
endif ()
add_test(NAME Win32Api.StaticTeardown COMMAND win32_api_teardown_test)
