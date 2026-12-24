cmake_minimum_required(VERSION 3.16)
project(pfcp-generator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/src/main.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/generator.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/parser.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/output_data.cpp
)

set(LIB_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/src/generator.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/parser.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/output_data.cpp
)

find_package(nlohmann_json 3.11.0 REQUIRED)
find_package(fmt REQUIRED)

add_executable(pfcp-generator ${SOURCES})
target_include_directories(pfcp-generator PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pfcp-generator PRIVATE nlohmann_json::nlohmann_json)
target_link_libraries(pfcp-generator PRIVATE fmt::fmt)

enable_testing()

add_executable(pfcp-tests
    ${CMAKE_CURRENT_LIST_DIR}/test/test.cpp
    ${CMAKE_CURRENT_LIST_DIR}/test/test_parser.cpp
    ${CMAKE_CURRENT_LIST_DIR}/test/test_generator.cpp
    ${LIB_SOURCES}
)
target_include_directories(pfcp-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pfcp-tests PRIVATE nlohmann_json::nlohmann_json fmt::fmt)

add_test(NAME pfcp-tests COMMAND pfcp-tests)
