set(TARGET mhook_tests)

add_executable(${TARGET}
  smoke_test.cpp
  fake_win32_api.cpp
  thread_safety_tests.cpp
  trampoline_struct_tests.cpp
  hook_placement_tests.cpp
  trampoline_alloc_tests.cpp
  mhook_header_tests.cpp
  mhook_wrapper_tests.cpp
  # Plain C (milestone 0006, ruling D2): proves mhook.h compiles as C and that
  # the C-linkage symbols link. C is enabled by the root project() defaults.
  mhook_c_abi_check.c
)
target_link_libraries(${TARGET} PRIVATE mhook GTest::gtest_main GTest::gmock)
# Tests call mhook internals through the private header mhook/src/mhook_internal.h.
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
# mhook_header_tests.cpp reads the public header to lint its Doxygen (ruling D6).
get_filename_component(MHOOK_PUBLIC_HEADER_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../include/mhook/mhook.h ABSOLUTE)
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

# Integration tests (milestone 0006 story 03.0, ruling D7): real in-process
# hooking through the public C ABI and the C++20 wrapper, with no fake Win32
# API. A separate executable, labelled `integration`, so the unit suite never
# runs real OS-level hooking: `ctest -L integration` runs only these. The
# tests use only the public headers, so src/ is not on their include path.
set(INTEGRATION_TARGET mhook_integration_tests)
file(GLOB INTEGRATION_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/integration/*.cpp)
add_executable(${INTEGRATION_TARGET} ${INTEGRATION_SOURCES})
target_link_libraries(${INTEGRATION_TARGET} PRIVATE mhook GTest::gtest_main)
if (MSVC)
  target_compile_options(${INTEGRATION_TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${INTEGRATION_TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()
if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(${INTEGRATION_TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
  target_link_options(${INTEGRATION_TARGET} PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
endif ()
gtest_discover_tests(${INTEGRATION_TARGET} DISCOVERY_MODE PRE_TEST PROPERTIES LABELS integration)
