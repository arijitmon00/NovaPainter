cmake_minimum_required(VERSION 3.24)
project(NovaPainter LANGUAGES CXX)

option(NOVA_BUILD_TESTS "Build Nova Painter core tests" ON)
option(NOVA_BUILD_APP "Build the Qt 6 Nova Painter desktop UI" OFF)
option(NOVA_WITH_XATLAS "Enable xatlas automatic UV unwrapping (downloads xatlas at configure time)" OFF)
option(NOVA_WITH_ASSIMP "Enable Assimp mesh-to-UV import adapter (requires xatlas)" OFF)
option(NOVA_WITH_MODEL_IMPORT "Enable OBJ/FBX model file loading in the desktop app (requires Assimp)" OFF)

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

if(NOVA_BUILD_APP)
    set(CMAKE_AUTOMOC ON)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Widgets)
    find_package(Vulkan REQUIRED)
    if(NOVA_WITH_MODEL_IMPORT)
        find_package(assimp CONFIG REQUIRED)
    endif()
    find_program(GLSLC_EXECUTABLE NAMES glslc HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/Bin32")
    if(NOT GLSLC_EXECUTABLE)
        message(FATAL_ERROR "glslc was not found. Install the Vulkan SDK and ensure its Bin folder is on PATH.")
    endif()

    set(NOVA_SHADER_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    file(MAKE_DIRECTORY "${NOVA_SHADER_DIR}")
    foreach(shader viewport.vert viewport.frag)
        add_custom_command(
            OUTPUT "${NOVA_SHADER_DIR}/${shader}.spv"
            COMMAND "${GLSLC_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${shader}"
                    -o "${NOVA_SHADER_DIR}/${shader}.spv"
            DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${shader}"
            VERBATIM)
        list(APPEND NOVA_SHADER_BINARIES "${NOVA_SHADER_DIR}/${shader}.spv")
    endforeach()
    add_custom_target(nova_shaders DEPENDS ${NOVA_SHADER_BINARIES})

    add_executable(nova_painter
        src/app/main.cpp
        src/app/main_window.h
        src/app/main_window.cpp
        src/app/viewport_placeholder.h
        src/app/viewport_placeholder.cpp
        src/render/vulkan_viewport.h
        src/render/vulkan_viewport.cpp
        src/texture/texture_image.h
        src/texture/texture_image.cpp)
    if(NOVA_WITH_MODEL_IMPORT)
        target_sources(nova_painter PRIVATE src/import/model_loader.cpp)
        if(TARGET assimp::assimp)
            target_link_libraries(nova_painter PRIVATE assimp::assimp)
        elseif(TARGET assimp)
            target_link_libraries(nova_painter PRIVATE assimp)
        else()
            message(FATAL_ERROR "Assimp was found, but no supported CMake target was exported")
        endif()
        target_compile_definitions(nova_painter PRIVATE NOVA_WITH_MODEL_IMPORT=1)
    endif()
    add_dependencies(nova_painter nova_shaders)
    target_compile_features(nova_painter PRIVATE cxx_std_20)
    target_compile_definitions(nova_painter PRIVATE
        NOVA_SHADER_DIR="${NOVA_SHADER_DIR}")
    target_link_libraries(nova_painter PRIVATE Qt6::Gui Qt6::Widgets Vulkan::Vulkan)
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
