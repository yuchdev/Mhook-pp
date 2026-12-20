cmake_minimum_required(VERSION 3.4)
project(mhook)

option(MHOOK_ENABLE_ASAN "Enable MSVC AddressSanitizer for Debug builds" OFF)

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

