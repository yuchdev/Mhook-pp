set(TARGET mhook)

# src/*.h are private headers (mhook_internal.h), listed for IDE visibility, as
# are the public headers (include/mhook/*.hpp: the header-only C++20 wrapper).
file(GLOB SOURCES src/*.cpp src/*.h include/mhook/*.h include/mhook/*.hpp)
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

# GoogleTest unit/mock tests (milestone 0003; docs/dev/testing.md). The tests
# call mhook::detail internals through src/mhook_internal.h, so the library is
# built identically with or without them (milestone 0005, ruling D4).
if (MHOOK_BUILD_TESTS)
  add_subdirectory(tests)
endif ()
