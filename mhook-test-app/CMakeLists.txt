set(TARGET mhook-test-app)

file(GLOB SOURCES src/*.cpp include/mhook-test-app/*.h)

add_executable(${TARGET} ${SOURCES})

target_link_libraries(${TARGET} mhook ws2_32)
add_dependencies(${TARGET} mhook)
target_compile_features(${TARGET} PUBLIC cxx_std_20)

# Warnings as errors (milestone 0002).
if (MSVC)
  target_compile_options(${TARGET} PRIVATE /W4 /WX)
else ()
  target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Werror)
endif ()
