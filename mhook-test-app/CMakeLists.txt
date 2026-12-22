set(TARGET mhook-test-app)

file(GLOB SOURCES src/*.cpp include/mhook-test-app/*.h)

add_executable(${TARGET} ${SOURCES})
# Demo-local headers, included as <mhook-test-app/...>.
target_include_directories(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(${TARGET} mhook ws2_32)
add_dependencies(${TARGET} mhook)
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
  # ASan-instrumented objects make the linker ignore /INCREMENTAL (LNK4300); say so explicitly.
  target_link_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
endif ()

# The project's single end-to-end test (milestone 0007 story 03.0): CTest
# launches the real mhook-test-app binary, which hooks real Windows APIs with
# no mocks and reports pass/fail through its exit code. Add further end-to-end
# scenarios as checks inside --e2e, never as a second e2e CTest entry. Gated on
# MHOOK_BUILD_TESTS because that is where the root CMakeLists calls
# enable_testing(); labelled `e2e` so `ctest -L unit` / `-L integration` skip it.
if (MHOOK_BUILD_TESTS)
  add_test(NAME mhook_e2e COMMAND ${TARGET} --e2e)
  # A hung hook (e.g. a thread-suspension edge case) fails instead of blocking CI.
  set_tests_properties(mhook_e2e PROPERTIES TIMEOUT 30 LABELS e2e)
endif ()
