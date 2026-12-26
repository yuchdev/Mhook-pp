cmake_minimum_required(VERSION 3.4)
project(mhook)

option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)
option(MHOOK_BUILD_TESTS "Build automated unit, mock, integration, and E2E tests" ON)

# /RTC is incompatible with /fsanitize=address. Strip it before any target or
# subdirectory is configured, GoogleTest included, so every directory scope
# inherits the stripped Debug flags.
if (MHOOK_ENABLE_ASAN AND MSVC)
  foreach (lang C CXX)
    while (CMAKE_${lang}_FLAGS_DEBUG MATCHES "(^|[ \t])[-/]RTC(1|s|u|su|us)($|[ \t])")
      string(REGEX REPLACE "(^|[ \t])[-/]RTC(1|s|u|su|us)($|[ \t])" " "
        CMAKE_${lang}_FLAGS_DEBUG "${CMAKE_${lang}_FLAGS_DEBUG}")
    endwhile ()
  endforeach ()
endif ()

# GoogleTest/GoogleMock via FetchContent, pinned to one release commit
# (milestone 0003; rationale in docs/dev/testing.md). Set MHOOK_BUILD_TESTS=OFF
# for a library-only build that does not fetch or build GoogleTest.
if (MHOOK_BUILD_TESTS)
  if (CMAKE_VERSION VERSION_LESS 3.18)
    message(FATAL_ERROR "MHOOK_BUILD_TESTS needs CMake 3.18 or newer "
      "(FetchContent_MakeAvailable, gtest_discover_tests DISCOVERY_MODE)")
  endif ()
  include(FetchContent)
  # Pinned by commit hash, not by the (movable) tag name. To upgrade, change
  # both the hash and the tag comment, and update docs/dev/testing.md.
  # No GIT_SHALLOW: a shallow clone cannot reliably fetch a bare commit hash.
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        b514bdc898e2951020cbdca1304b75f5950d1f59 # v1.15.2
  )
  # MSVC: link GoogleTest against the same dynamic CRT (/MD, /MDd) as this
  # project's targets, which do not override CMake's default CRT choice.
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  # GoogleTest is a build-time test dependency only; never install it.
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
  # An ASan-instrumented test binary must link ASan-instrumented GoogleTest:
  # the MSVC STL's container annotations otherwise mismatch (LNK2038
  # annotate_string / annotate_vector).
  if (MHOOK_ENABLE_ASAN AND MSVC)
    foreach (gtest_target gtest gtest_main gmock gmock_main)
      if (TARGET ${gtest_target})
        target_compile_options(${gtest_target} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
      endif ()
    endforeach ()
  endif ()
  enable_testing()
endif ()

add_subdirectory(disasm)
add_subdirectory(disasm-pp)
add_subdirectory(mhook)
add_subdirectory(mhook-test-app)

if (MHOOK_BUILD_TESTS)
  add_subdirectory(tests)
endif ()
