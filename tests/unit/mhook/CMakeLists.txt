set(TARGET mhook_tests)

add_executable(${TARGET}
  smoke_test.cpp
  trampoline_struct_tests.cpp
  hook_placement_tests.cpp
  mhook_header_tests.cpp
  # Plain C (milestone 0006, ruling D2): proves mhook.h compiles as C and that
  # the C-linkage symbols link. C is enabled by the root project() defaults.
  mhook_c_abi_check.c
)
target_link_libraries(${TARGET} PRIVATE mhook GTest::gtest_main GTest::gmock)
# Tests call mhook internals through the private header mhook/src/mhook_internal.h.
target_include_directories(${TARGET} PRIVATE ${CMAKE_SOURCE_DIR}/mhook/src)
# mhook_header_tests.cpp reads the public header to lint its Doxygen (ruling D6).
get_filename_component(MHOOK_PUBLIC_HEADER_PATH
  ${CMAKE_SOURCE_DIR}/mhook/include/mhook/mhook.h ABSOLUTE)
target_compile_definitions(${TARGET} PRIVATE MHOOK_PUBLIC_HEADER_PATH="${MHOOK_PUBLIC_HEADER_PATH}")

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
# the ASan runtime DLL on PATH just to build). Label `unit` (milestone 0006,
# ruling D7): `ctest -L unit` runs the fast suite without the integration tests.
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST PROPERTIES LABELS unit)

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
set_tests_properties(Win32Api.StaticTeardown PROPERTIES LABELS unit)
