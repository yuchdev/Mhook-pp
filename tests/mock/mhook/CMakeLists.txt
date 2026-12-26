set(TARGET mhook_mock_tests)

add_executable(${TARGET}
  fake_win32_api.cpp
  mock_win32_api.h
  thread_safety_tests.cpp
  trampoline_alloc_tests.cpp
  hook_transaction_tests.cpp
  win32_api_mock_tests.cpp
)
target_link_libraries(${TARGET} PRIVATE mhook GTest::gtest_main GTest::gmock)
target_include_directories(${TARGET} PRIVATE ${CMAKE_SOURCE_DIR}/mhook/src)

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
gtest_discover_tests(${TARGET} DISCOVERY_MODE PRE_TEST PROPERTIES LABELS mock)
