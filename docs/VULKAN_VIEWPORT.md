# Nova Painter 3D viewport and UV selection preview

The optional desktop preview target combines the Assimp importer, xatlas UV
generation, a Qt 6 UV canvas, and a Vulkan-backed 3D viewport.

## Features in this implementation

- Loads FBX, OBJ, glTF, GLB, DAE, and other Assimp-supported formats.
- Applies Assimp node transforms before collecting scene geometry.
- Combines scene meshes and runs xatlas once, producing one shared 0–1 atlas.
- Builds a render vertex stream using xatlas source-vertex remapping.
- Computes preview normals from the generated triangle topology.
- Draws indexed geometry with a small Vulkan 1.1-compatible graphics pipeline.
- Camera controls: right mouse drag orbits; middle mouse drag pans; wheel zooms.
- Face selection: click a triangle in either the 3D viewport or UV canvas.
  The selected triangle is highlighted in both panels.
- A minimal preview application provides Open Model and Fit View commands.

The target uses Qt's QVulkanWindow and QVulkanWindowRenderer. Qt manages the
Vulkan instance/device/swapchain integration; Nova Painter owns the mesh
buffers, pipeline, shaders, camera, and draw commands.

## Windows prerequisites

Install:
1. Visual Studio 2022 with the Desktop development with C++ workload.
2. CMake 3.24 or newer.
3. Qt 6 with the MSVC 2022 64-bit kit and Qt Widgets/Gui.
4. The Vulkan SDK, including Vulkan headers and glslangValidator.
5. Assimp built for the same x64 MSVC toolchain.
6. Internet access during the first configure, because CMake FetchContent
   downloads xatlas.

Make sure glslangValidator.exe is available on PATH. Qt and Assimp must use
compatible compiler/architecture builds.

## Configure and build

From a Visual Studio 2022 Developer PowerShell, run:

    cmake -S . -B build -A x64 ^
      -DNOVA_BUILD_TESTS=ON ^
      -DNOVA_WITH_XATLAS=ON ^
      -DNOVA_WITH_ASSIMP=ON ^
      -DNOVA_WITH_QT_UV_EDITOR=ON ^
      -DNOVA_WITH_VULKAN_VIEWPORT=ON ^
      -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"

Replace the Qt path with the installed Qt kit path. If Assimp is installed
through vcpkg, also pass its toolchain file:

    -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"

Build and run tests:

    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

Start the preview application:

    .\build\Release\nova_viewport_demo.exe

## Controls

- Right mouse drag: orbit camera.
- Middle mouse drag: pan camera.
- Mouse wheel: zoom.
- Left click on a visible 3D triangle: select it.
- Left click on a UV triangle: select it.
- View → Fit 3D and UV views: reset both views.

## Current limits

This is a viewport/import integration preview, not the finished Nova Painter
application. It currently uses a simple lit solid-color shader and recomputed
preview normals. It does not yet render imported material textures, PBR
channels, wireframe overlays, texture painting, gizmos, UV island editing,
undo/redo, drag-and-drop import, scene hierarchy, or persistent projects.
3D picking tests triangle geometry on the CPU. The renderer uses host-visible
buffers and waits for the device when replacing a mesh; this is correct for
the initial implementation but should be replaced with staging/device-local
buffers and deferred resource retirement for production-size assets.

The Qt/Vulkan/Assimp/xatlas target has not yet been compiled or run in this
repository environment. CI is added separately to verify the integrated build.
