set(TARGET disasm_pp_tests)

add_executable(${TARGET}
  smoke_test.cpp
  expected_test.cpp
  decode_battery_test.cpp
)
target_link_libraries(${TARGET} PRIVATE disasm-pp GTest::gtest_main GTest::gmock)
target_compile_features(${TARGET} PUBLIC cxx_std_20)

# Same warnings-as-errors gate as the product targets (milestone 0002).
if (MSVC)
  target_compile_options(${TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()

# Opt-in MSVC AddressSanitizer, Debug only (docs/dev/sanitizers.md). Mirrors
# mhook_tests: instrumented objects ignore incremental linking (LNK4300).
if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
  target_link_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
endif ()

include(GoogleTest)
# PRE_TEST: enumerate cases when ctest runs, so building never launches the
# binary (see tests/unit/mhook/CMakeLists.txt). Label `unit` (milestone 0006,
# ruling D7), selected by `ctest -L unit`.
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST PROPERTIES LABELS unit)
