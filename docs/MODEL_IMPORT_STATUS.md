# OBJ / FBX model import milestone

## Implemented source

- Added an Assimp-backed CPU model loader in `src/import/model_loader.h`
  and `src/import/model_loader.cpp`.
- Imports triangle geometry and copies positions, normals, and UV channel 0.
- Combines mesh geometry into one vertex/index collection and records the
  source mesh count.
- Added an optional desktop-app File > Import 3D Model command for OBJ and FBX.
- Reports the loaded vertex, triangle, and mesh counts in the status bar.

## Enable it

Configure the desktop app with both options enabled and Assimp installed:

```powershell
cmake -S . -B build -DNOVA_BUILD_APP=ON -DNOVA_WITH_MODEL_IMPORT=ON
cmake --build build --config Release
```

The Vulkan SDK, Qt 6.5 or newer, CMake 3.24 or newer, Visual Studio 2022,
and an Assimp CMake package must be available to CMake.

## Current limitation

This milestone loads model geometry into CPU memory and confirms the import
in the status bar. It does **not yet upload the imported vertices and indices
to Vulkan**, so the procedural cube remains in the viewport. Materials,
textures, node transforms, skinning, and animation are not imported by this
basic geometry loader. Runtime and Windows build validation are pending.
