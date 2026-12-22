cmake_minimum_required(VERSION 3.24)
project(NovaPainter LANGUAGES CXX)

option(NOVA_BUILD_TESTS "Build Nova Painter core tests" ON)

add_library(nova_uv_core
    src/uv/uv_mesh.cpp
)
target_include_directories(nova_uv_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/uv
)
target_compile_features(nova_uv_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(nova_uv_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(nova_uv_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(NOVA_BUILD_TESTS)
    enable_testing()
    add_executable(nova_uv_tests tests/uv_mesh_tests.cpp)
    target_link_libraries(nova_uv_tests PRIVATE nova_uv_core)
    add_test(NAME nova_uv_tests COMMAND nova_uv_tests)
endif()
