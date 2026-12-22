# Nova Painter

Professional Windows 3D texture-painting application project, designed around a C++20, Qt 6 and Vulkan 1.3 architecture.

## Development status

**Phase 1 source foundation is being prepared.** The Phase 1 package includes:
- Qt 6 desktop shell with dark theme and dockable workspace panels
- New, open, save and Save As for `.novaproj` project metadata
- Persistent settings with Basic and Advanced interface modes
- Workspace layout persistence
- Project Explorer and metadata autosave
- CMake / Visual Studio 2022 build configuration
- Unit-test source and Windows deployment / installer templates

The Phase 1 package does **not** yet include Vulkan rendering, FBX/OBJ importing, UV editing, texture painting, baking or texture export. Those are later development phases.

## Technology direction

- C++20, Qt 6 Widgets, CMake
- Visual Studio 2022 / MSVC x64
- Vulkan 1.3 (Phase 2)
- Assimp, xatlas, MikkTSpace, OpenImageIO and Intel Embree in later modules

## Build

See the Phase 1 package README for Windows installation and exact build instructions. Qt 6.6+ with the MSVC 2022 64-bit kit and CMake 3.24+ are required for Phase 1.

## License

No project license has been selected yet. Do not assume the code is open-source licensed until a LICENSE file is added.
