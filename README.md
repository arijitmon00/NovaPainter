# Nova Painter

Nova Painter is an in-development Windows 3D texturing application prototype.
The repository currently contains a standalone UV core and an optional
Assimp + xatlas + Qt 6 + Vulkan viewport preview.

## Current repository status

Implemented source modules:
- UV mesh core: connected-island discovery, island transforms, basic packing,
  and AABB overlap candidates.
- Optional xatlas adapter for automatic UV generation.
- Optional Assimp adapter for triangulated mesh import and source-vertex mapping.
- Qt 6 UV canvas with zoom, pan, triangle picking, and selection highlighting.
- Optional Qt Vulkan 3D viewport with indexed mesh drawing, orbit/pan/zoom,
  CPU face picking, and synchronized face selection between the 3D and UV views.
- A small preview application with Open Model and Fit View commands.\n- A renderer-independent PBR material layer core with channel images, visibility, opacity, grayscale masks, Normal/Multiply/Add/Screen blend modes, layer reorder/removal, and per-channel CPU compositing.
- A renderer-independent brush stroke sampler with pressure/tilt interpolation, spacing continuity, and a configurable dab limit.
- A CPU RGBA paint canvas reference rasterizer with hard/soft brush falloff and alpha compositing.
- CMake build options and GitHub Actions workflows.

This is not yet a complete Substance Painter replacement. Texture layers,
brush painting, PBR material editing, baking, texture export, project
serialization, and the full production application shell remain future work.
The desktop workspace now includes functional CPU painting in the UV editor and a basic
paint-layer list. The 3D viewport still does not sample the painted texture; layer masks,
blend controls, undo/redo, persistence and full PBR editing are not yet wired. The Qt/Vulkan/Assimp/xatlas
configuration must pass CI and be tested on a Windows machine with the required SDKs
before it should be treated as verified.

## Technology

- C++20 for the Nova Painter application modules.
- Qt 6 Widgets and QVulkanWindow.
- Vulkan for the 3D viewport preview.
- Assimp for importing model scenes.
- xatlas for automatic UV charting and packing.
- CMake 3.24 or newer.
- Visual Studio 2022 x64 on Windows.

## Default UV-core build

The default build does not download external libraries or require Qt:

    cmake -S . -B build -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

## Optional full viewport preview

Install Qt 6, the Vulkan SDK (including glslangValidator), and Assimp. The
first configure downloads the pinned xatlas source revision.

    cmake -S . -B build -A x64 ^
      -DNOVA_BUILD_TESTS=ON ^
      -DNOVA_WITH_XATLAS=ON ^
      -DNOVA_WITH_ASSIMP=ON ^
      -DNOVA_WITH_QT_UV_EDITOR=ON ^
      -DNOVA_WITH_VULKAN_VIEWPORT=ON ^
      -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"

Then build and test:

    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
    .\build\Release\nova_viewport_demo.exe

See docs/VULKAN_VIEWPORT.md for dependency setup and viewport limitations, and
 docs/UV_CPU_PAINTING.md for the current CPU painting workflow and boundaries.

## License

No license has been selected for the Nova Painter project itself. Do not
assume the project is open-source licensed until a LICENSE file is added.
Third-party dependencies retain their own licenses.
