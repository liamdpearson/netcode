cmake_minimum_required(VERSION 3.16)
project(netnode LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(app src/main.c)

if (WIN32)
    target_link_libraries(app PRIVATE ws2_32)
endif()
target_compile_options(app PRIVATE -Wall -Wextra)
set_target_properties(app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}
)

