set(TARGET mhook)

file(GLOB SOURCES src/*.cpp include/mhook/*.h)
include_directories(include)

add_library(${TARGET} ${SOURCES})

target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(${TARGET} PUBLIC disasm)
target_compile_features(${TARGET} PUBLIC cxx_std_20)
