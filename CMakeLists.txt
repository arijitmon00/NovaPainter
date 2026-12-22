cmake_minimum_required(VERSION 3.24)
project(NovaPainter LANGUAGES CXX)

option(NOVA_BUILD_TESTS "Build Nova Painter core tests" ON)
option(NOVA_WITH_XATLAS "Enable xatlas automatic UV unwrapping (downloads xatlas at configure time)" OFF)
option(NOVA_WITH_ASSIMP "Enable Assimp mesh-to-UV import adapter (requires xatlas)" OFF)
option(NOVA_WITH_QT_UV_EDITOR "Build the Qt 6 UV editor widget" OFF)
option(NOVA_WITH_VULKAN_VIEWPORT "Build the Qt 6 Vulkan 3D viewport and desktop preview app" OFF)

add_library(nova_uv_core
    src/uv/uv_mesh.cpp
    src/material/material_stack.cpp
    src/painting/brush_stroke.cpp
    src/painting/paint_canvas.cpp
    src/painting/paint_texture_upload.cpp)
target_include_directories(nova_uv_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/uv)
target_compile_features(nova_uv_core PUBLIC cxx_std_20)

if(NOVA_WITH_XATLAS)
    include(FetchContent)
    FetchContent_Declare(xatlas
        GIT_REPOSITORY https://github.com/jpcy/xatlas.git
        GIT_TAG f700c7790aaa030e794b52ba7791a05c085faf0c)
    # Upstream xatlas currently has no top-level CMakeLists.txt. Populate its
    # source tree and build the documented standalone xatlas.cpp implementation.
    FetchContent_MakeAvailable(xatlas)
    find_package(Threads REQUIRED)
    add_library(nova_xatlas STATIC ${xatlas_SOURCE_DIR}/source/xatlas/xatlas.cpp)
    target_include_directories(nova_xatlas PUBLIC ${xatlas_SOURCE_DIR}/source/xatlas)
    target_compile_features(nova_xatlas PUBLIC cxx_std_11)
    target_link_libraries(nova_xatlas PUBLIC Threads::Threads)
    set_target_properties(nova_xatlas PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_sources(nova_uv_core PRIVATE src/uv/xatlas_unwrap.cpp)
    target_link_libraries(nova_uv_core PUBLIC nova_xatlas)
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

if(NOVA_WITH_QT_UV_EDITOR OR NOVA_WITH_VULKAN_VIEWPORT)
    find_package(Qt6 REQUIRED COMPONENTS Gui Widgets)
    set_target_properties(nova_uv_core PROPERTIES AUTOMOC ON)
    target_sources(nova_uv_core PRIVATE
        src/ui/uv_editor_widget.cpp
        src/ui/uv_editor_widget.h
        src/ui/main_window.cpp
        src/ui/main_window.h)
    target_link_libraries(nova_uv_core PUBLIC Qt6::Gui Qt6::Widgets)
    target_compile_definitions(nova_uv_core PUBLIC NOVA_WITH_QT_UV_EDITOR=1)
endif()

if(NOVA_WITH_VULKAN_VIEWPORT)
    if(NOT NOVA_WITH_XATLAS OR NOT NOVA_WITH_ASSIMP)
        message(FATAL_ERROR "NOVA_WITH_VULKAN_VIEWPORT requires NOVA_WITH_XATLAS=ON and NOVA_WITH_ASSIMP=ON")
    endif()
    find_program(GLSLANG_VALIDATOR glslangValidator REQUIRED)
    set(NOVA_SHADER_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")
    file(MAKE_DIRECTORY "${NOVA_SHADER_OUTPUT_DIR}")
    set(NOVA_SHADER_OUTPUTS)
    foreach(SHADER viewport.vert viewport.frag)
        set(INPUT "${CMAKE_CURRENT_SOURCE_DIR}/shaders/${SHADER}")
        set(OUTPUT "${NOVA_SHADER_OUTPUT_DIR}/${SHADER}.spv")
        add_custom_command(
            OUTPUT "${OUTPUT}"
            COMMAND "${GLSLANG_VALIDATOR}" -V --target-env vulkan1.1 -o "${OUTPUT}" "${INPUT}"
            DEPENDS "${INPUT}"
            COMMENT "Compiling Vulkan shader ${SHADER}"
            VERBATIM)
        list(APPEND NOVA_SHADER_OUTPUTS "${OUTPUT}")
    endforeach()
    add_custom_target(nova_viewport_shaders DEPENDS ${NOVA_SHADER_OUTPUTS})
    add_dependencies(nova_uv_core nova_viewport_shaders)
    target_sources(nova_uv_core PRIVATE
        src/ui/viewport_mesh_data.h
        src/ui/vulkan_viewport_window.h
        src/ui/vulkan_viewport_window.cpp
        src/ui/vulkan_viewport_widget.h
        src/ui/vulkan_viewport_widget.cpp
        src/ui/vulkan_uv_selection_bridge.h)
    target_compile_definitions(nova_uv_core PRIVATE NOVA_SHADER_DIR="${NOVA_SHADER_OUTPUT_DIR}")
    add_executable(nova_viewport_demo src/app/viewport_demo_main.cpp)
    target_link_libraries(nova_viewport_demo PRIVATE nova_uv_core Qt6::Widgets)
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

    add_executable(nova_material_tests tests/material_stack_tests.cpp)
    target_link_libraries(nova_material_tests PRIVATE nova_uv_core)
    add_test(NAME nova_material_tests COMMAND nova_material_tests)

    add_executable(nova_painting_tests tests/brush_stroke_tests.cpp)
    target_link_libraries(nova_painting_tests PRIVATE nova_uv_core)
    add_test(NAME nova_painting_tests COMMAND nova_painting_tests)

    add_executable(nova_paint_canvas_tests tests/paint_canvas_tests.cpp)
    target_link_libraries(nova_paint_canvas_tests PRIVATE nova_uv_core)
    add_test(NAME nova_paint_canvas_tests COMMAND nova_paint_canvas_tests)

    add_executable(nova_paint_texture_upload_tests tests/paint_texture_upload_tests.cpp)
    target_link_libraries(nova_paint_texture_upload_tests PRIVATE nova_uv_core)
    add_test(NAME nova_paint_texture_upload_tests COMMAND nova_paint_texture_upload_tests)

    if(NOVA_WITH_XATLAS)
        add_executable(nova_xatlas_tests tests/xatlas_unwrap_tests.cpp)
        target_link_libraries(nova_xatlas_tests PRIVATE nova_uv_core)
        add_test(NAME nova_xatlas_tests COMMAND nova_xatlas_tests)
    endif()
endif()
