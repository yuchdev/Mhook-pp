set(TARGET mhook-test-app)

file(GLOB SOURCES src/*.cpp include/mhook-test-app/*.h)
set(E2E_SOURCES
  ${CMAKE_SOURCE_DIR}/tests/e2e/mhook-test-app/src/e2e_self_check.cpp
  ${CMAKE_SOURCE_DIR}/tests/e2e/mhook-test-app/include/mhook-test-app/e2e_self_check.h
)

add_executable(${TARGET} ${SOURCES} ${E2E_SOURCES})
# Demo-local headers, included as <mhook-test-app/...>.
target_include_directories(${TARGET} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_SOURCE_DIR}/tests/e2e/mhook-test-app/include
)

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
