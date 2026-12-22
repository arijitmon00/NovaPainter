# Automatic UV Unwrapping — Phase 4.2

## xatlas adapter

The files src/uv/xatlas_unwrap.h and src/uv/xatlas_unwrap.cpp add an optional xatlas unwrap adapter.

Inputs:
- Contiguous 3D position array.
- Triangle index array (three 32-bit indices per triangle).
- Atlas resolution, pixel padding, optional texel density, and chart rotation.

Outputs:
- UV coordinates normalized to 0–1.
- Source-position index (xref) for each generated UV vertex. xatlas can split vertices at chart seams.
- New triangle index array referencing generated UV vertices.
- Atlas dimensions and chart count.

## Enable xatlas

The default build does not download dependencies. Enable xatlas with:

    cmake -S . -B build -DNOVA_WITH_XATLAS=ON -DNOVA_BUILD_TESTS=ON
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

CMake FetchContent retrieves xatlas from its upstream Git repository and therefore requires network access. For reproducible release builds, replace the tracking master branch with a reviewed immutable commit SHA before shipping.

## Current limitations

- One indexed triangle mesh per unwrap call.
- No Assimp scene conversion or material handling yet.
- Generated UVs are not yet connected to UvMesh, Qt, Vulkan, or project serialization.
- The adapter is optional; the dependency-free UV core remains the default.
- xatlas mode has not yet been compiled or runtime-tested in this repository.

## Next

1. Pin xatlas to a reviewed commit and add CI coverage with NOVA_WITH_XATLAS=ON.
2. Add tests for seam vertex duplication, index validity, invalid input, and UV bounds.
3. Connect Assimp mesh import and persist the generated UV channel.
4. Add UV editor controls and undo/redo.
