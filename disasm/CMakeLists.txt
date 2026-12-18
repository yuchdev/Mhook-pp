set(TARGET disasm)

file(GLOB SOURCES src/*.c include/disasm/*.h)
include_directories(include)

add_library(${TARGET} ${SOURCES})

target_include_directories(${TARGET} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
