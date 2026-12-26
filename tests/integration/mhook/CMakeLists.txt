set(TARGET mhook_integration_tests)

file(GLOB SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(${TARGET} ${SOURCES})
target_link_libraries(${TARGET} PRIVATE mhook GTest::gtest)

if (MSVC)
  target_compile_options(${TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()

if (MHOOK_ENABLE_ASAN AND MSVC)
  target_compile_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/fsanitize=address>)
  target_link_options(${TARGET} PRIVATE $<$<CONFIG:Debug>:/INCREMENTAL:NO>)
endif ()

include(GoogleTest)
gtest_discover_tests(
  ${TARGET}
  DISCOVERY_MODE PRE_TEST
  PROPERTIES
    LABELS integration
    SKIP_REGULAR_EXPRESSION "MHOOK_TEST_SKIPPED"
)
