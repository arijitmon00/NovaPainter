# Vulkan viewport integration status

## Implemented

The Qt 6 desktop application now creates a `QVulkanInstance` and embeds a
`QVulkanWindow` in the central editor area when Vulkan instance creation
succeeds. The viewport renderer records a render pass that clears the color
and depth attachments each frame. If Vulkan instance creation fails, the
application falls back to the previous painted placeholder.

This confirms only the initial Qt/Vulkan window and swapchain-render-pass
integration at source level. It does not yet draw a mesh or implement a
camera, shaders, materials, texture painting, or GPU resource management.

## Build requirements

- Qt 6.5 or newer with Gui and Widgets modules.
- Vulkan SDK and a compatible graphics driver.
- Visual Studio 2022 with Desktop development with C++.
- CMake 3.24 or newer.

Configure from a Visual Studio Developer PowerShell:

```powershell
cmake -S . -B build -A x64 -DNOVA_BUILD_APP=ON -DNOVA_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH="C:/Qt/6.8.*/msvc2022_64"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Set `CMAKE_PREFIX_PATH` to the exact installed Qt kit. CMake must also find
the Vulkan SDK. If it cannot, set `Vulkan_SDK` or `VULKAN_SDK` to the SDK
installation directory and rerun configuration.

## Next

1. Validate build and runtime on Windows with Qt and Vulkan SDK installed.
2. Add swapchain-aware graphics pipeline and shader modules.
3. Add vertex/index buffers and a test mesh.
4. Add orbit, pan, zoom, perspective, and orthographic camera controls.
5. Connect Assimp scene import and PBR material resources.
