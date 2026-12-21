cmake_minimum_required(VERSION 3.16)

project(json_parser_c VERSION 0.0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(json_parser STATIC
    src/json_parser.c
)
target_include_directories(json_parser
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_executable(json_parser_example
    example/main.c
)
target_link_libraries(json_parser_example PRIVATE json_parser)

if(MSVC)
    target_compile_options(json_parser PRIVATE /W4)
    target_compile_options(json_parser_example PRIVATE /W4)
else()
    target_compile_options(json_parser PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(json_parser_example PRIVATE -Wall -Wextra -Wpedantic)
endif()
