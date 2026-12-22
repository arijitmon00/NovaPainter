# Nova Painter Qt 6 UI scaffold

## Current status

The first desktop editor shell is available behind the optional CMake flag
`NOVA_BUILD_APP`. It contains:

- Main window, menu bar, and painting toolbar.
- Asset library dock.
- Central viewport placeholder with a grid and axis guide.
- UV Editor dock placeholder.
- Layers dock placeholder.
- Bottom material shelf.

This is an interface scaffold, not a finished texturing application. The
viewport does not render meshes yet. Painting, layer compositing, UV editing,
asset loading, and Vulkan rendering are not connected.

## Build on Windows

Requirements:

- Visual Studio 2022 with the Desktop development with C++ workload.
- CMake 3.24 or newer.
- Qt 6.5 or newer, including the Qt Widgets component.

From a Visual Studio Developer PowerShell in the repository root, configure
with the Qt installation's CMake package path:

```powershell
cmake -S . -B build -A x64 -DNOVA_BUILD_APP=ON -DNOVA_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH="C:/Qt/6.8.*/msvc2022_64"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Replace the example Qt folder with the actual installed Qt version and kit.

Run the application:

```powershell
.\build\Release\nova_painter.exe
```

If the Qt kit is installed elsewhere, set `CMAKE_PREFIX_PATH` to the folder
containing `Qt6Config.cmake`.

## Next implementation steps

1. Replace the viewport placeholder with a Vulkan-backed viewport widget.
2. Add project and mesh import workflows.
3. Connect the UV editor to the existing UV core and xatlas adapter.
4. Implement real layer data, PBR channels, and painting tools.
5. Add automated UI and integration tests.
