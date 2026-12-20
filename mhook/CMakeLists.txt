set(TARGET mhook)

# src/*.h are private headers (mhook_internal.h), listed for IDE visibility.
file(GLOB SOURCES src/*.cpp src/*.h include/mhook/*.h)
include_directories(include)

add_library(${TARGET} ${SOURCES})

target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# All decoding goes through disasm-pp (milestone 0005, ruling D8); mhook uses no disasm header.
target_link_libraries(${TARGET} PUBLIC disasm-pp)
target_compile_features(${TARGET} PUBLIC cxx_std_20)

# Warnings as errors (milestone 0002).
if (MSVC)
  target_compile_options(${TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()

# Opt-in MSVC AddressSanitizer, Debug only (milestone 0002; docs/dev/sanitizers.md).
if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
endif ()

# GoogleTest unit/mock tests (milestone 0003; docs/dev/testing.md).
if (MHOOK_BUILD_TESTS)
  # Compiles the test-only entry points at the end of src/mhook.cpp
  # (mhook::test::Call*ForTest, declared in tests/mhook_test_hooks.h).
  target_compile_definitions(${TARGET} PRIVATE MHOOK_BUILD_TESTS)
  message(STATUS "mhook: MHOOK_BUILD_TESTS is ON - this mhook library contains "
    "test-only entry points (mhook::test::Call*ForTest); do not ship it")
  add_subdirectory(tests)
endif ()
