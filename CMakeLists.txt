cmake_minimum_required(VERSION 3.24)
project(NovaPainter LANGUAGES CXX)
option(NOVA_BUILD_TESTS "Build Nova Painter core tests" ON)
option(NOVA_WITH_XATLAS "Enable xatlas automatic UV unwrapping (downloads xatlas at configure time)" OFF)
option(NOVA_WITH_ASSIMP "Enable Assimp mesh-to-UV import adapter (requires xatlas)" OFF)
option(NOVA_WITH_QT_UV_EDITOR "Build the Qt 6 UV editor widget" OFF)

add_library(nova_uv_core src/uv/uv_mesh.cpp)
target_include_directories(nova_uv_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/uv)
target_compile_features(nova_uv_core PUBLIC cxx_std_20)

if(NOVA_WITH_XATLAS)
    include(FetchContent)
    set(XATLAS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(xatlas
        GIT_REPOSITORY https://github.com/jpcy/xatlas.git
        GIT_TAG master
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(xatlas)
    target_sources(nova_uv_core PRIVATE src/uv/xatlas_unwrap.cpp)
    target_link_libraries(nova_uv_core PUBLIC xatlas)
    target_compile_definitions(nova_uv_core PUBLIC NOVA_WITH_XATLAS=1)
endif()

if(NOVA_WITH_ASSIMP)
    if(NOT NOVA_WITH_XATLAS)
        message(FATAL_ERROR "NOVA_WITH_ASSIMP requires NOVA_WITH_XATLAS=ON")
    endif()
    find_package(assimp CONFIG REQUIRED)
    target_sources(nova_uv_core PRIVATE src/import/assimp_uv_import.cpp)
    if(TARGET assimp::assimp)
        target_link_libraries(nova_uv_core PUBLIC assimp::assimp)
    elseif(TARGET assimp)
        target_link_libraries(nova_uv_core PUBLIC assimp)
    else()
        message(FATAL_ERROR "Assimp was found, but no supported CMake target was exported")
    endif()
    target_compile_definitions(nova_uv_core PUBLIC NOVA_WITH_ASSIMP=1)
endif()

if(NOVA_WITH_QT_UV_EDITOR)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    set_target_properties(nova_uv_core PROPERTIES AUTOMOC ON)
    target_sources(nova_uv_core PRIVATE
        src/ui/uv_editor_widget.cpp
        src/ui/uv_editor_widget.h)
    target_link_libraries(nova_uv_core PUBLIC Qt6::Widgets)
    target_compile_definitions(nova_uv_core PUBLIC NOVA_WITH_QT_UV_EDITOR=1)
endif()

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
