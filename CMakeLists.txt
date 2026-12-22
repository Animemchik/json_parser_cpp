cmake_minimum_required(VERSION 3.16)

project(json VERSION 0.0.1 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(json STATIC
    src/json.cpp
    src/json_parser.cpp
    src/json_serializer.cpp
)
target_include_directories(json
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_executable(json_parser_example
    example/main.cpp
)
target_link_libraries(json_parser_example PRIVATE json)

add_executable(json_output_example
    example/output.cpp
)
target_link_libraries(json_output_example PRIVATE json)

add_executable(json_input_example
    example/input.cpp
)
target_link_libraries(json_input_example PRIVATE json)

if(BUILD_TESTING)
    add_executable(json_core_tests
        tests/json_core_tests.cpp
    )
    target_link_libraries(json_core_tests PRIVATE json)
    add_test(NAME json_core_tests COMMAND json_core_tests)

    add_executable(json_file_tests
        tests/json_file_tests.cpp
    )
    target_link_libraries(json_file_tests PRIVATE json)
    add_test(NAME json_file_tests COMMAND json_file_tests)
endif()

if(MSVC)
    target_compile_options(json PRIVATE /W4)
    target_compile_options(json_parser_example PRIVATE /W4)
    target_compile_options(json_output_example PRIVATE /W4)
    target_compile_options(json_input_example PRIVATE /W4)
    if(BUILD_TESTING)
        target_compile_options(json_core_tests PRIVATE /W4)
        target_compile_options(json_file_tests PRIVATE /W4)
    endif()
else()
    target_compile_options(json PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(json_parser_example PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(json_output_example PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(json_input_example PRIVATE -Wall -Wextra -Wpedantic)
    if(BUILD_TESTING)
        target_compile_options(json_core_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(json_file_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()
