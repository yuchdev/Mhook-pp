cmake_minimum_required(VERSION 3.4)
project(mhook)

option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)
option(MHOOK_BUILD_TESTS "Build GoogleTest-based unit/mock test targets" OFF)

# GoogleTest/GoogleMock via FetchContent, pinned to a release tag (milestone
# 0003; rationale in docs/dev/testing.md). Fetched and built only when tests
# are requested, so a library-only build never touches the network.
if (MHOOK_BUILD_TESTS)
  if (CMAKE_VERSION VERSION_LESS 3.14)
    message(FATAL_ERROR "MHOOK_BUILD_TESTS needs CMake 3.14 or newer (FetchContent_MakeAvailable)")
  endif ()
  include(FetchContent)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE
  )
  # MSVC: link GoogleTest against the same dynamic CRT (/MD, /MDd) as this
  # project's targets, which do not override CMake's default CRT choice.
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  # GoogleTest is a build-time test dependency only; never install it.
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
  enable_testing()
endif ()

if (MHOOK_ENABLE_ASAN AND MSVC)
  foreach (lang C CXX)
    while (CMAKE_${lang}_FLAGS_DEBUG MATCHES "(^|[ \t])[-/]RTC(1|s|u|su|us)($|[ \t])")
      string(REGEX REPLACE "(^|[ \t])[-/]RTC(1|s|u|su|us)($|[ \t])" " "
        CMAKE_${lang}_FLAGS_DEBUG "${CMAKE_${lang}_FLAGS_DEBUG}")
    endwhile ()
  endforeach ()
endif ()

add_subdirectory(disasm)
add_subdirectory(mhook)
add_subdirectory(mhook-test-app)

