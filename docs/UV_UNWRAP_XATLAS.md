# Automatic UV Unwrapping — Phase 4.2

## xatlas adapter

The files `src/uv/xatlas_unwrap.h` and `src/uv/xatlas_unwrap.cpp` provide an optional xatlas unwrap adapter.

Inputs:
- Contiguous 3D position array.
- Triangle index array (three 32-bit indices per triangle).
- Atlas resolution, pixel padding, optional texel density, and chart rotation.

Outputs:
- UV coordinates normalized to 0–1.
- Source-position index (`xref`) for each generated UV vertex. xatlas can split vertices at chart seams.
- New triangle index array referencing generated UV vertices.
- Atlas dimensions and chart count.

## Assimp adapter

The optional Assimp adapter is implemented in:
- `src/import/assimp_uv_import.h`
- `src/import/assimp_uv_import.cpp`

Call `nova::import::generate_uvs_for_assimp_mesh(const aiMesh&, options)` for one Assimp mesh. The mesh must already be triangulated; use `aiProcess_Triangulate` when importing the scene.

The output contains a new position/UV vertex mapping and triangle indices. Use `source_vertex_indices[i]` to find the original Assimp vertex for generated vertex `i`. This is important because xatlas may duplicate vertices at UV seams. Replace or append the generated UV channel in the renderer's mesh data using the returned indices; do not assume the generated vertex count equals the Assimp vertex count.

This adapter handles one mesh only. It does not yet import an entire Assimp scene, preserve material assignments, node transforms, bones, or animation.

## Enable xatlas

The default build does not download dependencies. Enable xatlas with:

    cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

CMake FetchContent retrieves xatlas from its upstream Git repository and therefore requires network access.

## Enable Assimp + xatlas

Install an Assimp development package that exports the CMake config package, then configure:

    cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_WITH_ASSIMP=ON -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

The Assimp option requires xatlas. The project currently expects either the `assimp::assimp` or `assimp` CMake target.

## Current limitations and verification

- One indexed triangle mesh per unwrap call.
- The adapter is not yet connected to the Qt file-import workflow, Vulkan mesh buffers, or project serialization.
- The default dependency-free UV core remains the standard CI build.
- Optional xatlas/Assimp builds and runtime behavior must be validated on a machine with those dependencies installed. Do not treat the basic UV-core CI job as proof that optional adapters compile.

## Next engineering steps

1. Add optional-dependency CI coverage on Windows and Linux.
2. Add automated tests for xatlas seam vertex duplication, output index validity, invalid input, and UV bounds.
3. Add an Assimp scene importer that preserves mesh/material/node relationships.
4. Connect generated UV data to the UV editor, undo/redo, and project serialization.
