# Vulkan cube viewport milestone

## What this milestone adds

- GLSL vertex and fragment shaders compiled to SPIR-V by the Vulkan SDK
  `glslc` tool during the CMake build.
- A Vulkan graphics pipeline created after the Qt swapchain is ready.
- A procedural 36-vertex cube drawn with `vkCmdDraw` (no vertex buffer yet).
- A push constant controlling continuous Y-axis rotation.
- A dark viewport clear color and a simple per-face color material.

## Build requirements

- Qt 6.5+ with Gui and Widgets.
- Vulkan SDK with `glslc` available in the SDK Bin directory.
- A Vulkan 1.3-capable driver.
- Visual Studio 2022 and CMake 3.24+.

```powershell
cmake -S . -B build -A x64 -DNOVA_BUILD_APP=ON -DNOVA_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH="C:/Qt/6.8.*/msvc2022_64"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Use the actual installed Qt kit path in place of the example.

## Limitations

This is a renderer bring-up test, not yet the production viewport. It draws
one procedural cube; it does not import user meshes, use vertex/index
buffers, implement camera controls, depth-tested scene rendering, PBR
materials, textures, or painting. Runtime and build validation still need
to be performed on a Windows machine with the required SDKs and driver.
