set(TARGET disasm-pp)

# C++20 wrapper over the frozen, vendored disasm C library (milestone 0004).
file(GLOB SOURCES src/*.cpp include/disasm-pp/*.hpp)

add_library(${TARGET} ${SOURCES})

target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# PRIVATE: no disasm-pp public header includes a disasm header. CMake still
# propagates the static library's link dependency to consumers.
target_link_libraries(${TARGET} PRIVATE disasm)
# C++20 is declared here, never on disasm (a pure C target).
target_compile_features(${TARGET} PUBLIC cxx_std_20)

# Warnings as errors (milestone 0002 convention).
if (MSVC)
  target_compile_options(${TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()

# Opt-in MSVC AddressSanitizer, Debug only (docs/dev/sanitizers.md).
if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
endif ()

# GoogleTest decode battery (milestone 0004, story 03.0; docs/dev/testing.md).
if (MHOOK_BUILD_TESTS)
  add_subdirectory(tests)
endif ()
